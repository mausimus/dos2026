/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

void utils_init();
void utils_end();

u16 random_bit();
u16 random(u16 range);

u32 get_free_xtd();
u8 *get_mem(u32 size);
