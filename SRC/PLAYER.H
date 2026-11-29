/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "ASSETS.H"
#include "COMMON.H"

typedef struct {
  Object obj;
  // float position
  s32 fx;
  s32 fy;
  // velocity
  s16 vx;
  s16 vy;
} Player;

void update_player(u8 key);
