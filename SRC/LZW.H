/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

extern u32 max_data_len;

void lzw_decrunch(u8 *in_buf, u8 *out_buf, u32 out_size);
