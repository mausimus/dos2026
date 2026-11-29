/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

void timer_init();
void timer_wait(u16 t);
u32 get_ticks();
void timer_end();
