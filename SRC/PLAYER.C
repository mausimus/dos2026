/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <stdlib.h>

#include "ASSETS.H"
#include "AUDIO.H"
#include "COMMON.H"
#include "GAME.H"
#include "KEYBOARD.H"
#include "PLAYER.H"
#include "TIMER.H"
#include "VENDOR.H"

static const u8 fish_scores[NUM_FISH] = {50, 60, 70, 80, 90, 100};

static s16 MAP_COORD(s32 x) {
  if (x < 0)
    x += F_WIDTH;
  if (x >= F_WIDTH)
    x -= F_WIDTH;
  return x >> 6;
}

static bool player_can_move(Object *object, s16 x, s16 y) {
  return can_move(object, x, y);
}

static void move_player() {
  if (key_state[KEY_UP]) {
    player.vy -= ACC_Y;
  }
  if (key_state[KEY_RIGHT]) {
    player.vx += ACC_X;
  }
  if (key_state[KEY_DOWN]) {
    player.vy += ACC_Y;
  }
  if (key_state[KEY_LEFT]) {
    player.vx -= ACC_X;
  }

  if (player.obj.has_fish) {
    if (player.vx > MAX_VX_F)
      player.vx = MAX_VX_F;
    else if (player.vx < -MAX_VX_F)
      player.vx = -MAX_VX_F;
    if (player.vy > MAX_VY_F)
      player.vy = MAX_VY_F;
    else if (player.vy < -MAX_VY_F)
      player.vy = -MAX_VY_F;
  } else {
    if (player.vx > MAX_VX)
      player.vx = MAX_VX;
    else if (player.vx < -MAX_VX)
      player.vx = -MAX_VX;
    if (player.vy > MAX_VY)
      player.vy = MAX_VY;
    else if (player.vy < -MAX_VY)
      player.vy = -MAX_VY;
  }
  bool moved = false;

  if (player.vx != 0 &&
      player_can_move(&player.obj, MAP_COORD(player.fx + player.vx),
                      player.obj.y)) {
    player.fx += player.vx;
    if (player.fx < 0)
      player.fx += F_WIDTH;
    if (player.fx >= F_WIDTH)
      player.fx -= F_WIDTH;
    player.obj.x = MAP_COORD(player.fx);
    moved = true;
  }
  if (player.vy != 0 && player_can_move(&player.obj, player.obj.x,
                                        MAP_COORD(player.fy + player.vy))) {
    player.fy += player.vy;
    player.obj.y = MAP_COORD(player.fy);
    moved = true;
  }

  if (moved && ((game.ticks % 6) == 0))
    player.obj.cel++;

  if (player.vx != 0 || player.vy != 0) {
    s16 ax = abs(player.vx);
    s16 ay = abs(player.vy);
    if (ax > ay) {
      if (player.vx > 0)
        player.obj.dir = 1;
      else
        player.obj.dir = 3;
    } else if (ay > ax) {
      if (player.vy > 0)
        player.obj.dir = 2;
      else
        player.obj.dir = 0;
    }
  }

  if (player.vx > 0) {
    player.vx -= DEC_X;
    if (player.vx < 0)
      player.vx = 0;
  } else if (player.vx < 0) {
    player.vx += DEC_X;
    if (player.vx > 0)
      player.vx = 0;
  }
  if (player.vy > 0) {
    player.vy -= DEC_Y;
    if (player.vy < 0)
      player.vy = 0;
  } else if (player.vy < 0) {
    player.vy += DEC_Y;
    if (player.vy > 0)
      player.vy = 0;
  }
}

static bool is_pickable(u16 x, u16 y) {
  const s16 hx = player.obj.x;
  const s16 hy = player.obj.y;
  switch (player.obj.dir) {
    case 0:
      return x >= hx - (TILE_W / 2) && x <= hx + (TILE_W / 2) &&
             y >= hy - (TILE_H) && y <= hy + PICK_Y;
      break;
    case 1:
      return x >= hx - PICK_X && x <= hx + (TILE_W) &&
             y >= hy - (TILE_H / 2) && y <= hy + (TILE_H / 2);
      break;
    case 2:
      return x >= hx - (TILE_W / 2) && x <= hx + (TILE_W / 2) &&
             y >= hy - PICK_Y && y <= hy + (TILE_H);
      break;
    case 3:
      return x >= hx - (TILE_W) && x <= hx + PICK_X &&
             y >= hy - (TILE_H / 2) && y <= hy + (TILE_H / 2);
      break;
  }
  return false;
}

static void apply_bonus(bool final) {
  switch (game.num_alerts) {
    case 0:
      game.stealth_bonus = 2000;
      break;
    case 1:
      game.stealth_bonus = 500;
      break;
    case 2:
      game.stealth_bonus = 100;
      break;
  }
  if (game.ticks < 3 * 60 * TPS) {
    game.time_bonus = (5 * 3 * 60 * TPS - game.ticks) / TPS;
    game.time_bonus -= (game.time_bonus % 10);
  }
  if (final)
    game.lives_bonus += game.lives * 100;
  game.score += game.stealth_bonus;
  game.score += game.time_bonus;
  game.score += game.lives_bonus;
}

static void player_drop() {  // are we in exit?
  if (TILE_AT_X(player.obj.x) == EXIT_TX &&
      TILE_AT_Y(player.obj.y) == EXIT_TY && player.obj.has_fish != MOUSE) {
    // drop in bowl
    game.score += fish_scores[player.obj.has_fish - 1];
    game.level_take += fish_scores[player.obj.has_fish - 1];
    game.num_fishes++;
    player.obj.has_fish = 0;
    audio_sfx(SFX_POINTS);
    start_fx(player.obj.x, player.obj.y, 1);
    draw_take(game.num_fishes);
    if (game.num_fishes == WIN_FISH) {
      apply_bonus(game.level == NUM_MAPS - 1);
      game.dialog_ticks = get_ticks();
      if (game.level == NUM_MAPS - 1) {
        game.state = GameWon;
        audio_music(MUSIC_WIN);
      } else {
        game.state = LevelCompleted;
        audio_music(MUSIC_LEVEL);
      }
    }
  } else {
    if (player.obj.has_fish == MOUSE) {
      mouse.obj.x = TILE_CX(TILE_AT_X(player.obj.x));
      mouse.obj.y = TILE_CY(TILE_AT_Y(player.obj.y));
      mouse.ttx = 0;
      mouse.tty = 0;
      mouse.obj.active = true;
      audio_sfx(SFX_SQUEAK);
    } else {
      // drop fish on ground
      fishes[0].value = player.obj.has_fish;
      fishes[0].x = player.obj.x;
      fishes[0].y = player.obj.y;
      audio_sfx(SFX_DROP);
    }
    player.obj.has_fish = 0;
    start_fx(player.obj.x, player.obj.y, 1);
  }
}

static void player_pick() {
  // is mouse nearbly?
  if (mouse.obj.active && is_pickable(mouse.obj.x, mouse.obj.y)) {
    mouse.obj.active = false;
    player.obj.has_fish = MOUSE;
    audio_sfx(SFX_SQUEAK);
    return;
  }
  // is there a fish to pick up?
  for (int f = 0; f < MAX_FISH; f++) {
    // ignore if picking up mouse
    if (fishes[f].value && fishes[f].value != MOUSE) {
      // look in player direction only
      if (is_pickable(fishes[f].x, fishes[f].y)) {
        player.obj.has_fish = fishes[f].value;
        fishes[f].value = 0;
        audio_sfx(SFX_PICKUP);
        start_fx(fishes[f].x, fishes[f].y, 0);
        bool alerted = false;
        for (Vendor *v = vendors; v < vendors_end; v++) {
          if (v->state == Idle || v->state == Alert1) {
            if (vendor_sees(v, VENDOR_PICK_CONE * TILE_W,
                            VENDOR_PICK_CONE * TILE_H)) {
              if (v->state == Idle) {
                // vendor coming back home doesn't aggro
                if (vendor_home(v)) {
                  vendor_alert(v);
                  alerted = true;
                }
              } else {
                // extra-aggro
                v->state = Alert2;
                v->obj.icon = 3;
                v->tracking = false;
                alerted = true;
              }
            }
          }
        }
        if (alerted)
          audio_sfx(SFX_ALERT);
        break;
      }
    }
  }
}

void update_player(u8 key) {
  // check if caught
  for (Vendor *v = vendors; v < vendors_end; v++) {
    if (v->state == Alert1 || v->state == Alert2) {
      s16 dx = player.obj.x - v->obj.x;
      s16 dy = player.obj.y - v->obj.y;
      if (abs(dx) <= TILE_W / 2 && abs(dy) <= TILE_H / 2) {
        game.lives--;
        if (game.lives == 0) {
          game.state = GameOver;
          audio_music(MUSIC_GAMEOVER);
        } else {
          game.state = Caught;
          audio_music(MUSIC_CAUGHT);
        }
        return;
      }
      // if vendor see us carrying mouse, deaggro
      if (player.obj.has_fish == MOUSE &&
          vendor_sees(v, VENDOR_PICK_CONE * TILE_W,
                      VENDOR_PICK_CONE * TILE_H)) {
        vendor_deaggro(v);
      }
    }
  }

  move_player();

  if (key == KEY_CTRL) {
    if (player.obj.has_fish) {
      player_drop();
    } else {
      player_pick();
    }
  }
}
