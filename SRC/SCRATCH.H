/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

void scratch_init();
void scratch_dirty(u8 draw_page, u16 x, u16 y, u16 w, u16 h, u8 planes);
void scratch_restore(u8 draw_page, u8 screen_page, u8* image, u8 plane);
void scratch_clear(u8 draw_page);
