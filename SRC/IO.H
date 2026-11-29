/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

void io_init();
void io_end();
u32 io_len(const char *file);
u32 io_load(const char *file, void *buf, u32 size);
u32 io_read(void *buf, u32 size);
void io_cache(const char* file, u32 size);
