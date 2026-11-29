/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "ASSETS.H"
#include "COMMON.H"

typedef enum
{
  Idle = 0,
  Alert1 = 1,
  Alert2 = 2,
  Sleep = 3
} VendorState;

typedef struct {
  Object obj;
  // default enclosure tiles
  s16 etx;
  s16 ety;
  s16 etw;
  s16 eth;
  // target
  s16 ttx;
  s16 tty;
  s16 cooldown;
  u8 speed;
  s16 kawaii;
  VendorState state;
  bool tracking;
} Vendor;

typedef struct {
  Object obj;
  s16 ttx;
  s16 tty;
  s16 cooldown;
} Mouse;

void update_vendor(Vendor *vendor);
void vendor_alert(Vendor* vendor);
void vendor_deaggro(Vendor *vendor);
void update_mouse(Mouse *mouse);
bool vendor_sees(Vendor *vendor, u16 cone_w, u16 cone_h);
bool vendor_home(Vendor *vendor);
