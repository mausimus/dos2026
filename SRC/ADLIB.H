/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

void adlib_out(u8 chip, u8 reg, u8 value);
void adlib_init(u8 chip);
bool adlib_opl3();
