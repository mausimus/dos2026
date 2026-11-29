/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

#define END_SIZE 1920

extern u8 *pages[2];

void ega_gfx(bool ega);
void ega_text();
void ega_vsync();
void ega_flip(u8 p);
void ega_clear(u8 p, u8 c);
void ega_image_box(u8 p, u16 x, u16 y, u16 w, u16 h, u8 *image);
void ega_write_mask(u8 mask);
void ega_read_plane(u8 plane);

// asm
u32 __watcall ega_addr(u8 p, u16 x, u16 y);
u32 __watcall ega_ofs(u16 x, u16 y);
void __watcall ega_fill(u32 dest, u16 w, u16 h, u8 v);
void __watcall ega_sprite(u32 dest, u8 w, u8 h, u8 *data);
void __watcall ega_sprite_clip(u32 dest, u8 w, u8 h, u8 *data, u8 skip);
void __watcall ega_set_color(u8 col, u8 val);
void __watcall vga_set_color(u8 col, u32 bgr);
void __watcall ega_string(u32 dest, u8 shift, const char *c, u8 *font);
// string size (unrounded)
void __watcall ega_string_wh(const char* c, u8* font, u16* w, u16* h);
// string size (w rounded up to 8)
void __watcall ega_string_wh8(const char* c, u8* font, u16* w, u16* h);
// image (640) to image (640)
void __watcall ega_copy(u32 src, u32 dest, u16 w, u16 h);
// image (640) to linear (0)
void __watcall ega_read(u32 dest, u32 buf, u16 w, u16 h);
// linear (0) to image (640)
void __watcall ega_write(u32 dest, u32 buf, u16 w, u16 h);
// shift interleaved sprite data (image & mask) by number of bits
void __watcall ega_shift2(u8 *src, u8 *dest, u8 shift, u16 count);
