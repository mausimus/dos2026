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
#include "UTILS.H"
#include "VENDOR.H"

static bool object_try_move(Object *obj, u8 dir, s8 speed) {
  // try to move
  s16 dx = 0, dy = 0;
  switch (dir) {
    case 0:
      dy = -speed;
      break;
    case 1:
      dx = speed;
      break;
    case 2:
      dy = speed;
      break;
    case 3:
      dx = -speed;
      break;
  }
  if (can_move(obj, obj->x + dx, obj->y + dy)) {
    obj->dir = dir;
    if (game.ticks % 3 == 0)  // slow down y
      dy = 0;
    obj->x += dx;
    obj->y += dy;
    if (obj->x < 0)
      obj->x += MAP_W;
    if (obj->x >= MAP_W)
      obj->x -= MAP_W;
    if ((dx != 0 || dy != 0) && DIV4(obj->x + obj->y))
      obj->cel++;
    return true;
  }
  return false;
}

static bool object_go_to(Object *obj, u16 tx, u16 ty, s8 speed) {
  u16 sx = TILE_AT_X(obj->x);
  u16 sy = TILE_AT_Y(obj->y);
  s16 dcx = TILE_CX(sx) - (s16)obj->x;
  s16 dcy = TILE_CY(sy) - (s16)obj->y;
  u8 dir = obj->dir;
  if (sx == tx && sy == ty) {
    // go to tile center
    if (dcx == 0 && dcy == 0)
      return true;

    if (dcx < 0)
      dir = 3;
    else if (dcx > 0)
      dir = 1;
    else if (dcy < 0)
      dir = 0;
    else if (dcy > 0)
      dir = 2;
    object_try_move(obj, dir, speed);
    return false;
  }
  u8 dirs = nav_dirs(sx, sy, tx, ty);
  if ((dirs & (1 << dir)) == 0) {
    // current dir no longer valid, need to change
    if (dirs & 1)
      dir = 0;
    else if (dirs & 2)
      dir = 1;
    else if (dirs & 4)
      dir = 2;
    else if (dirs & 8)
      dir = 3;
  }
  switch (dir) {
    case 0:
    case 2:
      // we want to go up/down
      if (dcx == 0)
        break;
      else if (dcx < 0)
        dir = 3;
      else
        dir = 1;
      break;
    case 1:
    case 3:
      // we want to go left/right
      if (dcy == 0)
        break;
      else if (dcy < 0)
        dir = 0;
      else
        dir = 2;
      break;
  }
  object_try_move(obj, dir, speed);
  return false;
}

static void vendor_go_home(Vendor *vendor) {
  do {
    vendor->ttx = vendor->etx + random(vendor->etw);
    vendor->tty = vendor->ety + random(vendor->eth);
  } while (tile_blocked(vendor->ttx, vendor->tty));
}

void vendor_deaggro(Vendor *vendor) {
  vendor->state = Idle;
  vendor->kawaii = 0;
  vendor->obj.icon = 0;
  vendor->ttx = 0;
  vendor->tty = 0;
  vendor->cooldown = 70;
  vendor->speed = 2;
  vendor->tracking = false;
  vendor_go_home(vendor);
}

bool vendor_home(Vendor *vendor) {
  s16 tx = TILE_AT_X(vendor->obj.x) - vendor->etx;
  s16 ty = TILE_AT_Y(vendor->obj.y) - vendor->ety;
  return tx >= 0 && tx < vendor->etw && ty >= 0 && ty < vendor->eth;
}

static u8 look_dir(Vendor *vendor) {
  s16 dx = player.obj.x - vendor->obj.x;
  if (dx > TILES_W * TILE_W / 2)
    dx -= TILES_W * TILE_W;
  else if (dx < -TILES_W * TILE_W / 2)
    dx += TILES_W * TILE_W;
  s16 dy = player.obj.y - vendor->obj.y;
  if (dy <= 0 && abs(dx) <= -dy)
    return 0;
  if (dx >= 0 && abs(dy) < dx)
    return 1;
  if (dy >= 0 && abs(dx) <= dy)
    return 2;
  if (dx <= 0 && abs(dy) < -dx)
    return 3;
  return 0;
}

bool vendor_sees(Vendor *vendor, u16 cone_w, u16 cone_h) {
  if (!vendor->obj.active)
    return false;
  // view cone
  s16 vx = vendor->obj.x;
  s16 vy = vendor->obj.y;
  switch (vendor->obj.dir) {
    case 0:
      vy += 4;
      break;
    case 1:
      vx -= 4;
      break;
    case 2:
      vy -= 4;
      break;
    case 3:
      vx += 4;
  }
  s16 dx = player.obj.x - vx;
  if (dx > TILES_W * TILE_W / 2)
    dx -= TILES_W * TILE_W;
  else if (dx < -TILES_W * TILE_W / 2)
    dx += TILES_W * TILE_W;
  s16 dy = player.obj.y - vy;
  if (abs(dx) > cone_w + 4 || abs(dy) > cone_h + 4)
    return false;
  switch (vendor->obj.dir) {
    case 0:
      return dy <= -4 && abs(dx) <= -dy;
    case 1:
      return dx >= 4 && abs(dy) < dx;
    case 2:
      return dy >= 4 && abs(dx) <= dy;
    case 3:
      return dx <= -4 && abs(dy) < -dx;
  }
  return false;
}

void vendor_alert(Vendor *vendor) {
  vendor->state = Alert1;
  vendor->obj.icon = 2;
  vendor->cooldown = 17 + random(35);
  vendor->tracking = false;
  game.num_alerts++;
}

void update_vendor(Vendor *vendor) {
  if (!vendor->obj.active)
    return;

#ifdef DEBUG
  vendor->obj.debug =
      vendor_sees(vendor, VENDOR_PICK_CONE * TILE_W, VENDOR_PICK_CONE * TILE_H);
#endif

  if (vendor->state == Idle) {
    if (player.obj.has_fish && player.obj.has_fish != MOUSE &&
        vendor_home(vendor) &&
        vendor_sees(vendor, TILE_W * VENDOR_CARRY_CONE,
                    TILE_H * VENDOR_CARRY_CONE)) {
      vendor_alert(vendor);
      audio_sfx(SFX_ALERT);
      return;
    }
    s16 dx = player.obj.x - vendor->obj.x;
    s16 dy = player.obj.y - vendor->obj.y;
    if (abs(dx) < TILE_W / 2 && abs(dy) < TILE_H / 2) {
      vendor->kawaii++;
      if (vendor->kawaii >= 2 * TPS) {
        vendor->state = Sleep;
        vendor->kawaii = 0;
        vendor->obj.icon = 4;
        vendor->cooldown = 4 * TPS + random(3) * TPS;
        return;
      } else if (vendor->kawaii >= TPS / 2) {
        vendor->obj.icon = 5;
      }
    } else {
      vendor->kawaii = 0;
      vendor->obj.icon = 0;
    }

    // are we seeing cat?
    if (vendor->tracking) {
      if (!vendor_sees(vendor, TILE_W * TRACK_END_CONE,
                       TILE_H * TRACK_END_CONE)) {
        vendor->tracking = false;
        vendor->obj.icon = 0;
      } else {
        // continue keeping an eye
        vendor->obj.dir = look_dir(vendor);
        if (vendor->obj.icon == 0)  // not if kawaii
          vendor->obj.icon = 1;
        return;
      }
    } else if (vendor_home(vendor) &&
               vendor_sees(vendor, TILE_W * TRACK_START_CONE,
                           TILE_H * TRACK_START_CONE)) {
      // start tracking the cat
      vendor->tracking = true;
      vendor->obj.icon = 1;
      return;
    }
  }

  if (vendor->cooldown-- > 0)
    // freeze
    return;

  switch (vendor->state) {
    case Idle: {
      if (DIV4(game.ticks) || (vendor->speed == 2 && EVEN(game.ticks))) {
        // do we have a target
        if (vendor->ttx != 0 || vendor->tty != 0) {
          if (object_go_to(&vendor->obj, vendor->ttx, vendor->tty, 1)) {
            // reset target
            vendor->ttx = 0;
            vendor->tty = 0;
            vendor->cooldown = TPS + random(2 * TPS);
            vendor->speed = 1;
          }
        } else {
          if (random_bit()) {
            // change direction
            vendor->obj.dir = random(4);
            vendor->cooldown = TPS + random(2 * TPS);
          } else {
            // find new target within enclosure
            vendor_go_home(vendor);
          }
        }
      }
      break;
    }
    case Alert1:
    case Alert2: {
      // are we standing on the fish?
      if (fishes[0].value && abs(fishes[0].x - vendor->obj.x) <= TILE_W / 2 &&
          abs(fishes[0].y - vendor->obj.y) <= TILE_H / 2) {
        fishes[0].value = 0;
        vendor_deaggro(vendor);
        vendor->cooldown = TPS / 2;
        return;
      }

      // half speed if not angry
      u16 tx = TILE_AT_X(player.obj.x);
      u16 ty = TILE_AT_Y(player.obj.y);
      object_go_to(&vendor->obj, tx, ty, 1);
      if (vendor->state == Alert2 && ODD(game.ticks))
        object_go_to(&vendor->obj, tx, ty, 1);
      break;
    }
    case Sleep:
      vendor->state = Idle;
      vendor->obj.icon = 0;
      vendor->cooldown = TPS / 2;
      break;
  }
}

void update_mouse(Mouse *mouse) {
  if (!mouse->obj.active && player.obj.has_fish != MOUSE) {
    mouse->obj.active = true;
    mouse->ttx = 0;
    mouse->tty = 0;
    // spawn in edge tile
    s16 tx, ty;
    do {
      if (random_bit()) {
        tx = random(TILES_W);
        ty = random_bit() ? (TILES_H - 1) : 0;
      } else {
        tx = random_bit() ? (TILES_W - 1) : 0;
        ty = random(TILES_H);
      }
    } while (tile_blocked(tx, ty) || (tx == EXIT_TX && ty == EXIT_TY));
    mouse->obj.x = TILE_CX(tx);
    mouse->obj.y = TILE_CY(ty);
    mouse->cooldown = 0;
  }
  if (mouse->obj.active) {
    if (mouse->cooldown-- > 0) {
      return;
    }
    if (mouse->ttx != 0 || mouse->tty != 0) {
      if (object_go_to(&mouse->obj, mouse->ttx, mouse->tty, 2)) {
        // arrived
        mouse->ttx = 0;
        mouse->tty = 0;
        mouse->cooldown = 35 + random(35);
      }
    }
    if (mouse->ttx == 0 && mouse->tty == 0) {
      // new target
      do {
        mouse->ttx = random(TILES_W);
        mouse->tty = random(TILES_H);
      } while (tile_blocked(mouse->ttx, mouse->tty));
    }
  }
}
