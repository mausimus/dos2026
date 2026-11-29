/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "ASSETS.H"
#include "COMMON.H"
#include "EGAVGA.H"
#include "GAME.H"
#include "IO.H"
#include "UTILS.H"
#include "VIDEO.H"

#define SCORE_X 66
#define SCORE_Y 12
#define SCORE_W 48
#define SCORE_H 12

Player player;
Vendor vendors[MAX_VENDORS];
Vendor *vendors_end = vendors;
Fish fishes[MAX_FISH];
Mouse mouse;
Game game;
FX fx;

u16 tile_cx[TILES_W + 1];
u16 tile_cy[TILES_H + 1];
u8 tile_at_x[MAP_W + 1];
u8 tile_at_y[MAP_H + 1];

static u16 last_score;
static u16 score_x = SCORE_X;
static Image score_bg;
static s32 next_fish;
static Map map;

// offsets when carrying fish
static const s16 fish_dx[4] = {0, 15, 0, -15};
static const s16 fish_dy[4] = {-12, -10, -10, -10};

// offsets for fish over tiles
static const s8 fish_ys[64] = {0,  0,  0,  0,  0,  0,  -1, -2,
                               -1, -2, -2, -1, -1, -2, -1, -3};

// fish spawn areas
// clang-format off
static const u8 fish_qtr_x[MAX_FISH] = {
    0,
    0,
    0,
    TILES_W / 2,
    TILES_W / 2,
    TILES_W / 2,
    TILES_W / 2,
    0  // starting corner
};

static const u8 fish_qtr_y[MAX_FISH] = {
    0,
    0,
    0,
    0,
    0,
    TILES_H / 2,
    TILES_H / 2,
    TILES_H / 2 // starting corner
};
// clang-format on

#define BANK(x, y) ((x) + (y) * TILES_W)
#define INDEX(sx, sy, dx, dy) \
  (BANK(sx, sy) * TILES_W * TILES_H + dx + dy * TILES_W)

// precomputed navigation map; for each (source tile)->(target tile) pair,
// bits determine which directions lead to it (can be more than one)
static u8 nav_map[NAV_SIZE];
static u8 tile_map[TILES_W * TILES_H];

u8 nav_dirs(u8 sx, u8 sy, u8 dx, u8 dy) {
  u32 index = INDEX(sx, sy, dx, dy);
  u32 ofs = index >> 1;
  u32 shift = ((index & 1) << 2);
  return nav_map[ofs] >> shift;
}

static void activate_vendor(s16 etx, s16 ety, s16 etw, s16 eth) {
  vendors_end->obj.active = true;
  vendors_end->etx = etx;
  vendors_end->ety = ety;
  vendors_end->etw = etw;
  vendors_end->eth = eth;
  s16 tx, ty;
  do {
    tx = vendors_end->etx + random(vendors_end->etw);
    ty = vendors_end->ety + random(vendors_end->eth);
  } while (tile_blocked(tx, ty));
  vendors_end->obj.x = TILE_CX(tx);
  vendors_end->obj.y = TILE_CY(ty);
  vendors_end->obj.dir = random(4);
  vendors_end++;
}

static bool tile_fishable(u16 tx, u16 ty) {
  if (tx >= TILES_W || ty >= TILES_H)
    return false;
  return map.tiles[(ty << 5) + tx] == 1;
}

static void spawn_fish(bool initial) {
  for (int f = 1; f < MAX_FISH; f++) {
    if (!fishes[f].value) {
      // find spot
      while (true) {
        u8 tx;
        u8 ty;
        if (initial) {
          // equal-ish distribution
          tx = random(TILES_W / 2);
          ty = random(TILES_H / 2);
          tx += fish_qtr_x[f];
          ty += fish_qtr_y[f];
        } else {
          tx = random(TILES_W);
          ty = random(TILES_H);
          if (tx < 8 && ty > 8 && random_bit()) {
            // if close to start, reduce chance by half
            continue;
          }
        }

        if (tile_fishable(tx, ty)) {
          fishes[f].x = TILE_CX(tx);
          fishes[f].y = TILE_CY(ty);
          bool taken = false;
          for (int g = 0; g < MAX_FISH; g++)
            // no double fish
            if (fishes[g].value && fishes[g].x == fishes[f].x &&
                fishes[g].y == fishes[f].y) {
              taken = true;
              break;
            }
          if (!taken) {
            fishes[f].value = random(NUM_FISH) + 1;
            u8 tileno = tile_map[tx + TILES_W * ty];
            fishes[f].yofs = fish_ys[tileno];
            break;
          }
        }
      }
      break;
    }
  }
}

void update_fishes() {
  if (next_fish-- <= 0) {
    spawn_fish(false);
    next_fish = TPS * (5 + random(6));  // spawn fishes every 5 to 10 seconds
  }
}

void game_init() {
  for (int i = 0; i < TILES_W + 1; i++) tile_cx[i] = i * TILE_W + TILE_W / 2;
  for (int i = 0; i < TILES_H + 1; i++) tile_cy[i] = i * TILE_H + TILE_H / 2;
  for (int i = 0; i < MAP_W + 1; i++) tile_at_x[i] = i / TILE_W;
  for (int i = 0; i < MAP_H + 1; i++) tile_at_y[i] = i / TILE_H;

  score_bg.w = SCORE_W;
  score_bg.h = SCORE_H;
  score_bg.plane_size = SCORE_W * SCORE_H / 8;
  score_bg.data = get_mem(SCORE_W * SCORE_H / 4);
}

void game_new() {
  game.level = STARTING_MAP;
  game.lives = STARTING_LIVES;
  game.ticks = 0;
  game.target = 0;
  game.state = Starting;
  last_score = 0;
  game.score = 0;
}

void game_level(u8 m, bool entry) {
  next_fish = 0;
  game.level = m;
  game.ticks = 0;
  game.target = 0;
  game.state = Starting;
  game.new_level = false;
  game.dialog_ticks = 0;
  if (entry) {
    game.num_fishes = 0;
    game.num_alerts = 0;
    game.level_take = 0;
    game.time_bonus = 0;
    game.stealth_bonus = 0;
    game.lives_bonus = 0;
    game.new_level = true;
  }

  player.obj.cel = 0;
  player.obj.dir = 0;
  player.obj.cw = 8;
  player.obj.ch = 2;
  player.obj.x = EXIT_CX;
  player.obj.y = EXIT_CY;
  player.obj.has_fish = 0;
  player.obj.icon = 0;
  player.obj.active = true;
  player.obj.debug = false;
  player.obj.views = cat_s;
  player.fx = player.obj.x << 6;
  player.fy = player.obj.y << 6;
  player.vx = 0;
  player.vy = 0;

  for (int v = 0; v < MAX_VENDORS; v++) {
    Vendor *vendor = vendors + v;
    vendor->obj.cel = 0;
    vendor->obj.dir = 0;
    vendor->obj.cw = 8;
    vendor->obj.ch = 2;
    vendor->obj.views = vendor_s;
    vendor->obj.has_fish = 0;
    vendor->obj.icon = 0;
    vendor->obj.active = false;
    vendor->obj.debug = false;
    vendor->cooldown = 0;
    vendor->kawaii = 0;
    vendor->ttx = 0;
    vendor->tty = 0;
    vendor->state = Idle;
    vendor->tracking = false;
  }
  vendors_end = vendors;
  mouse.obj.active = false;
  mouse.obj.icon = 0;
  mouse.obj.cel = 0;
  mouse.obj.cw = 0;
  mouse.obj.ch = 0;
  mouse.obj.dir = 0;
  mouse.obj.has_fish = false;
  mouse.obj.debug = false;
  mouse.obj.views = mouse_s;
  mouse.obj.x = 0;
  mouse.obj.y = 0;
  mouse.ttx = 0;
  mouse.tty = 0;
  mouse.cooldown = 0;

  fx.active = false;

  if (entry)
    for (int f = 0; f < MAX_FISH; f++) {
      fishes[f].value = 0;
      fishes[f].yofs = 0;
    }
  else
    fishes[0].value = 0;

  if (entry) {
    // render tiles
    char map_file[] = "MAP0.MAP";
    map_file[3] += m;
    io_load(map_file, tile_map, TILES_W * TILES_H);
    video_bg_clear();
    for (int ty = 0; ty < TILES_H; ty++)
      for (int tx = 0; tx < TILES_W; tx++) {
        u8 tileno = tile_map[tx + TILES_W * ty];
        u8 tile_x = tileno % TILES_W;
        u8 tile_y = tileno / TILES_W;
        u8 *src = tiles.data + ega_ofs(tile_x * TILE_W, tile_y * TILE_H);
        video_bg_tile(MARGIN_LEFT + tx * TILE_W, MARGIN_TOP + ty * TILE_H,
                      src, src + tiles.plane_size);
      }

    // load nav map
    char nav_file[] = "MAP0.NAZ";
    nav_file[3] += m;
    io_load(nav_file, nav_map, NAV_SIZE);

    // load tiles
    char til_file[] = "MAP0.TIL";
    til_file[3] += m;
    io_load(til_file, map.tiles, TILE_STRIDE * TILES_H);
  } else {
    // refresh lives bg
    u8 *src = tiles.data + ega_ofs(2 * TILE_W, 1 * TILE_H);
    video_dirty(MARGIN_LEFT, MARGIN_TOP, TILE_W, TILE_H, 3);
    video_bg_tile(MARGIN_LEFT, MARGIN_TOP, src, src + tiles.plane_size);
  }

  switch (m) {
    case 0:
      activate_vendor(2, 7, 2, 4);
      activate_vendor(8, 5, 4, 5);
      activate_vendor(16, 9, 4, 3);
      activate_vendor(9, 0, 5, 2);
      activate_vendor(16, 1, 4, 3);
      activate_vendor(6, 14, 1, 2);
      activate_vendor(22, 8, 2, 3);
      activate_vendor(2, 0, 3, 3);
      activate_vendor(13, 15, 3, 2);
      activate_vendor(23, 1, 1, 3);
      break;
    case 1:
      activate_vendor(7, 11, 11, 3);
      activate_vendor(9, 4, 6, 2);
      activate_vendor(21, 12, 3, 3);
      activate_vendor(22, 4, 3, 2);
      activate_vendor(1, 4, 2, 3);
      break;
    case 2:
      activate_vendor(3, 10, 8, 4);
      activate_vendor(2, 2, 3, 5);
      activate_vendor(8, 2, 3, 5);
      activate_vendor(14, 11, 7, 3);
      activate_vendor(15, 7, 6, 3);
      activate_vendor(16, 2, 8, 2);
      break;
    case 3:
      activate_vendor(2, 12, 4, 1);
      activate_vendor(9, 14, 4, 2);
      activate_vendor(16, 12, 4, 3);
      activate_vendor(22, 11, 2, 4);
      activate_vendor(19, 6, 4, 2);
      activate_vendor(14, 5, 3, 4);
      activate_vendor(9, 8, 2, 3);
      activate_vendor(3, 6, 3, 3);
      activate_vendor(1, 1, 7, 3);
      activate_vendor(10, 3, 2, 2);
      activate_vendor(15, 2, 4, 2);
      activate_vendor(23, 2, 2, 2);
      break;
  }

  char buf[2] = {0, 0};
  buf[0] = '0' + game.lives;
  video_bg_string(20, SCORE_Y, buf, 3);
  draw_take(game.num_fishes);
  if (entry) {
    score_x = SCORE_X;
    video_grab_bg(score_x, SCORE_Y, &score_bg);
  }
  last_score = 0xFFFFu;
  draw_score(game.score);

  for (int fc = 1; fc < MAX_FISH; fc++) {
    spawn_fish(true);
  }
}

void draw_take(u8 count) {
  video_bg_sprite(MARGIN_LEFT, MARGIN_TOP + MAP_H - TILE_H, &score_s, count);
}

void draw_score(u16 score) {
  if (last_score != score) {
    char st[10];
    sprintf(st, "%d", score);
    u16 w, h;
    ega_string_wh(st, font, &w, &h);
    video_bg_image(score_x, SCORE_Y, &score_bg);
    video_bg_string(score_x + 32 - w, SCORE_Y, st, 3);
    last_score = score;
  }
}

bool tile_blocked(u16 tx, u16 ty) {
  if (tx >= TILES_W || ty >= TILES_H)
    return true;
  return map.tiles[(ty << 5) + tx] != 0;
}

static bool map_blocked(s16 x, s16 y) {
  if (y < 0 || y >= MAP_H)
    return true;
  if (x < 0)
    x += MAP_W;
  else if (x >= MAP_W)
    x -= MAP_W;
  u16 tx = TILE_AT_X(x);
  u16 ty = TILE_AT_Y(y);
  return map.tiles[(ty << 5) + tx] != 0;
}

bool can_move(Object *object, s16 x, s16 y) {
  if (map_blocked(x - (s16)object->cw, y - (s16)object->ch) ||
      map_blocked(x + (s16)object->cw, y - (s16)object->ch) ||
      map_blocked(x + (s16)object->cw, y + (s16)object->ch) ||
      map_blocked(x - (s16)object->cw, y + (s16)object->ch))
    return false;

  // collide non-alert vendors against player
  if (object == &player.obj) {
    for (Vendor *v = vendors; v < vendors_end; v++) {
      if (v->obj.active && v->obj.icon != 2 && v->obj.icon != 3) {
        if (abs(x - v->obj.x) < 4 && abs(y - v->obj.y) < 4)
          return false;
      }
    }
  } else if (object->icon != 2 && object->icon != 3 && object != &mouse.obj) {
    if (abs(x - player.obj.x) < 4 && abs(y - player.obj.y) < 4)
      return false;
  }
  return true;
}

void draw_object(Object *object) {
  if (!object->active)
    return;

  Sprite *s = object->views + object->dir;

  if (object->has_fish && object->dir == 0) {
    if (fx.active && fx.type == 2) {
      Sprite *fxs = fx_s + fx.type;
      video_sprite(fx.x - fxs->dx, fx.y - fxs->dy, fxs, fx.cel);
    }
    video_sprite(object->x - fish_s.dx + fish_dx[0],
                 object->y - fish_s.dy + fish_dy[0], &fish_s,
                 object->has_fish - 1);
  }

  video_sprite(object->x - s->dx, object->y - s->dy, s,
               object->cel % s->num_cels);

  if (object->x - s->dx < 0) {
    video_sprite(object->x - s->dx + MAP_W, object->y - s->dy, s,
                 object->cel % s->num_cels);
  } else if (object->x - s->dx + s->w >= MAP_W) {
    video_sprite(object->x - s->dx - MAP_W, object->y - s->dy, s,
                 object->cel % s->num_cels);
  }

  if (object->has_fish && object->dir != 0) {
    s16 dx = fish_dx[object->dir], dy = fish_dy[object->dir];
    u8 cel = object->has_fish - 1;
    if (object->has_fish != MOUSE) {
      if (object->dir == 1)
        cel = MOUSE;
      else if (object->dir == 3)
        cel = MOUSE + 1;
    }
    video_sprite(object->x - fish_s.dx + dx, object->y - fish_s.dy + dy,
                 &fish_s, cel);
    if (fx.active && fx.type == 2) {
      Sprite *fxs = fx_s + fx.type;
      video_sprite(fx.x - fxs->dx, fx.y - fxs->dy, fxs, fx.cel);
    }
  }

  if (object->icon)
    video_sprite(object->x - object->views[0].dx + 5,
                 object->y - object->views[0].dy - 18, &icons_s,
                 object->icon - 1);
#ifdef DEBUG
  else if (object->debug)
    video_sprite(object->x - object->views[0].dx + 5,
                 object->y - object->views[0].dy - 18, &icons_s, 2);
#endif
}

void draw_fish(Fish *fish) {
  if (!fish->value)
    abort();
  video_sprite(fish->x - fish_s.dx, fish->y - fish_s.dy + fish->yofs, &fish_s,
               fish->value - 1);
}

void start_fx(s16 x, s16 y, u8 type) {
  fx.active = true;
  fx.x = x;
  fx.y = y;
  fx.type = type;
  fx.time = FX_TIME;
  fx.cel = 0;
}

void update_fx() {
  if (fx.active) {
    if (fx.time-- == 0) {
      fx.cel++;
      if (fx.cel == fx_s[fx.type].num_cels) {
        fx.active = false;
      } else {
        fx.time = FX_TIME;
      }
    }
  } else if (player.obj.has_fish && player.obj.has_fish != MOUSE &&
             (game.ticks % (2 * TPS)) == 0) {
    start_fx(player.obj.x + fish_dx[player.obj.dir],
             player.obj.y + fish_dy[player.obj.dir] + 10, 2);
  }
}
