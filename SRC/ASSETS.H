/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

#define FONT_SIZE (256 * 24 + 256)
#define SCREEN_SIZE (WIDTH * HEIGHT / 8)
#define CACHE_THRESHOLD 500000

typedef struct {
  u8 w;
  u8 h;
  // number of frames
  u8 num_cels;
  // whether we have bit-shifted variants
  bool shifts;
  // number of color planes
  u8 planes;
  u16 cel_size;
  u32 plane_size;
  // hotspot delta
  u8 dx;
  u8 dy;
  u8 *data;
} Sprite;

typedef struct {
  u16 w;
  u16 h;
  u16 plane_size;
  u8 planes;
  u8 *data;
} Image;

typedef struct {
  u8 tiles[TILE_STRIDE * TILES_W];
} Map;

typedef struct {
  // position of hotspot
  s16 x;
  s16 y;
  // direction and animation cel
  u8 dir;
  u8 cel;
  // collision width/height delta
  u8 cw;
  u8 ch;
  u8 has_fish;
  u8 icon;
  bool debug;
  bool active;
  Sprite *views;
} Object;

// special effect animation
typedef struct {
  s16 x;
  s16 y;
  u8 type;
  s16 time;
  u8 cel;
  bool active;
} FX;

extern u8 font[FONT_SIZE];
extern Image tiles;
extern Image crate;
extern Sprite fish_s;
extern Sprite icons_s;
extern Sprite score_s;
extern Sprite vendor_s[4];
extern Sprite mouse_s[4];
extern Sprite cat_s[4];
extern Sprite fx_s[3];
extern Sprite frame_s;

void assets_load();
void assets_font();

u8 *cel_data(Sprite *sprite, u8 cel, u8 shift, u8 plane);
