/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "ASSETS.H"

void video_init(bool ega);
void video_end();
void video_restore();
void video_clear();
void video_title();
void video_image_slice(u16 x, u16 y, u16 sx, u16 sy, u16 w, u16 h, Image *image);
void video_sprite(s16 x, s16 y, Sprite *sprite, u8 cel);
void video_bg_sprite(u16 x, u16 y, Sprite* sprite, u8 cel); // bake into background
void video_bg_image(u16 x, u16 y, Image *img);
void video_string(u16 x, u16 y, const char* text, u8 c);
void video_string_r(u16 x, u16 y, const char* text, u8 c);
void video_string_c(u16 x, u16 y, const char* text, u8 c);
void video_bg_string(u16 x, u16 y, const char* text, u8 c); // bake into background
void video_message(u16 w, u16 h, const char* text);
void video_dirty(u16 x, u16 y, u16 w, u16 h, u8 planes);
void video_grab_bg(u16 x, u16 y, Image* image);
void video_prefade();
void video_fadein();
void video_swap();
void video_bg_clear();
void video_bg_tile(u16 x, u16 y, u8* plane0, u8* plane1);
void video_frame(u16 x, u16 y, u16 w, u16 h);
