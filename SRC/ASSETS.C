/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <dos.h>
#include <malloc.h>
#include <string.h>

#include "ASSETS.H"
#include "EGAVGA.H"
#include "IO.H"
#include "UTILS.H"

u8 font[FONT_SIZE];
Image tiles;
Image crate;
Sprite fish_s;
Sprite icons_s;
Sprite score_s;
Sprite vendor_s[4];
Sprite mouse_s[4];
Sprite cat_s[4];
Sprite fx_s[3];
Sprite frame_s;

static void load_sprite(const char *file, Sprite *spr, bool shifts, u8 planes, u8 dx,
                 u8 dy) {
  u8 header[4];
  u32 nr, size;
  nr = io_load(file, header, 4);
  spr->num_cels = header[1];
  spr->w = header[2];
  spr->h = header[3];
  spr->shifts = shifts;
  spr->planes = planes;
  spr->dx = dx;
  spr->dy = dy;
  spr->cel_size = 2 * (u16)spr->w * (u16)spr->h / 8;
  size = header[1] * spr->cel_size;
  spr->data = get_mem(size * (shifts ? 8 : 1) * (u32)planes);
  spr->plane_size = size * (shifts ? 8 : 1);
  memset(spr->data, 0, spr->plane_size * planes);
  u32 shifted_step = (spr->num_cels * spr->cel_size);
  u16 cel_size_half = spr->cel_size >> 1;

  for (int p = 0; p < planes; p++) {
    // load plane
    u8 *plane_start = spr->data + p * spr->plane_size;
    nr = io_read(plane_start, size);
    ASSERT(nr == size)
    // generate bit-shifted variants
    if (shifts) {
      u8 *source_cel = plane_start;
      for (int cel = 0; cel < spr->num_cels; cel++) {
        u8 *shifted_cel = source_cel + shifted_step;
        for (int shift = 1; shift < 8; shift++) {
          ega_shift2(source_cel, shifted_cel, shift, cel_size_half);
          shifted_cel += shifted_step;
        }
        source_cel += spr->cel_size;
      }
    }
  }
}

u8 *cel_data(Sprite *sprite, u8 cel, u8 shift, u8 plane) {
  // sprite data layout:
  // all cels plane 0 shift 0
  // all cels plane 0 shift 1
  // all cels plane 0 shift 2
  // ...
  // all cels plane 1 shift 0
  // all cels plane 1 shift 1
  // all cels plane 1 shift 2
  // ...
  if (!sprite->shifts || shift == 0)
    return sprite->data + cel * sprite->cel_size +
           (plane * sprite->plane_size);
  return sprite->data + (shift * sprite->cel_size * sprite->num_cels) +
         cel * sprite->cel_size + (plane * sprite->plane_size);
}

void assets_font() {
  io_load("FONT.IMG", font, FONT_SIZE);
}

void assets_load() {
  load_sprite("CAT0.SPR", cat_s, true, 3, 19, 24);
  load_sprite("CAT1.SPR", cat_s + 1, true, 3, 19, 24);
  load_sprite("CAT2.SPR", cat_s + 2, true, 3, 19, 24);
  load_sprite("CAT3.SPR", cat_s + 3, true, 3, 19, 24);

  load_sprite("VENDOR0.SPR", vendor_s, true, 3, 16, 51);
  load_sprite("VENDOR1.SPR", vendor_s + 1, true, 3, 16, 51);
  load_sprite("VENDOR2.SPR", vendor_s + 2, true, 3, 16, 51);
  load_sprite("VENDOR3.SPR", vendor_s + 3, true, 3, 16, 51);

  load_sprite("MOUSE0.SPR", mouse_s, true, 3, 12, 10);
  load_sprite("MOUSE1.SPR", mouse_s + 1, true, 3, 12, 10);
  load_sprite("MOUSE2.SPR", mouse_s + 2, true, 3, 12, 10);
  load_sprite("MOUSE3.SPR", mouse_s + 3, true, 3, 12, 10);

  load_sprite("ICONS.SPR", &icons_s, true, 3, 14, 10);
  load_sprite("FISH.SPR", &fish_s, true, 3, 12, 6);
  load_sprite("SCORE.SPR", &score_s, false, 3, 0, 0);

  load_sprite("FISHPICK.SPR", fx_s, true, 2, 12, 10);
  load_sprite("FISHDROP.SPR", fx_s + 1, true, 2, 12, 10);
  load_sprite("WATERDRP.SPR", fx_s + 2, true, 2, 12, 10);
  load_sprite("FRAME.SPR", &frame_s, false, 3, 0, 0);

  tiles.data = get_mem(WIDTH * TILE_H * 2 / 4);
  tiles.w = WIDTH;
  tiles.h = TILE_H * 2;
  tiles.plane_size = WIDTH * TILE_H * 2 / 8;
  io_load("TILES.IMG", tiles.data, WIDTH * TILE_H * 2 / 4);

  crate.data = get_mem(WIDTH * TILE_H * 2 / 4);
  crate.w = WIDTH;
  crate.h = TILE_H * 2;
  crate.plane_size = WIDTH * TILE_H / 4;
  io_load("CRATE.IMG", crate.data, WIDTH * TILE_H * 2 / 4);

  if (get_free_xtd() > CACHE_THRESHOLD) {
    // precache all files if we've got the RAMs
    io_cache("MAP1.MAP", TILES_W * TILES_H);
    io_cache("MAP1.TIL", TILE_STRIDE * TILES_H);
    io_cache("MAP1.NAZ", NAV_SIZE);
    io_cache("MAP2.MAP", TILES_W * TILES_H);
    io_cache("MAP2.TIL", TILE_STRIDE * TILES_H);
    io_cache("MAP2.NAZ", NAV_SIZE);
    io_cache("MAP3.MAP", TILES_W * TILES_H);
    io_cache("MAP3.TIL", TILE_STRIDE * TILES_H);
    io_cache("MAP3.NAZ", NAV_SIZE);
    io_cache("TITLE0.IMZ", SCREEN_SIZE);
    io_cache("TITLE1.IMZ", SCREEN_SIZE);
    io_cache("TITLE2.IMZ", SCREEN_SIZE);
    io_cache("END.BIN", END_SIZE);
  }
}
