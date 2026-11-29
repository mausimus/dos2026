/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <malloc.h>
#include <string.h>

#include "ASSETS.H"
#include "COMMON.H"
#include "EGAVGA.H"
#include "IO.H"
#include "SCRATCH.H"
#include "TIMER.H"
#include "UTILS.H"
#include "VIDEO.H"

// EGA masks
#define WRITE_PLANE0 0
#define WRITE_PLANE1 1
#define WRITE_PLANE2 2
#define WRITE_MASK0 1
#define WRITE_MASK1 2
#define WRITE_MASK2 4
#define WRITE_MASK3 8

static u8 draw_page;

// base image 640x350
static Image base;

// pre-rendered dialog frame
static Image frame;
static u16 frame_w, frame_h;

void video_init(bool ega) {
  ega_gfx(ega);
  ega_write_mask(WRITE_MASK0 | WRITE_MASK1 | WRITE_MASK2 | WRITE_MASK3);
  ega_clear(0, 0);
  ega_clear(1, 0);

  // base image
  base.w = WIDTH;
  base.h = HEIGHT;
  base.plane_size = WIDTH * HEIGHT / 8;
  base.planes = 3;
  base.data = (u8 *)get_mem(3 * base.plane_size);
  memset(base.data, 0, 3 * base.plane_size);

  frame.w = WIDTH;
  frame.h = HEIGHT;
  frame.plane_size = WIDTH * HEIGHT / 8;
  frame.planes = 3;
  frame.data = (u8 *)get_mem(3 * frame.plane_size);
  memset(frame.data, 0, 3 * frame.plane_size);

  scratch_init();
  video_swap();
  video_swap();
}

void video_end() {
  ega_text();
}

void video_sprite(s16 x, s16 y, Sprite *sprite, u8 cel) {
  u32 clip_ofs = 0;
  u8 clip_h = sprite->h;
  u8 clip_w = sprite->w;
  u8 skip_w = 0;
  u8 shift = MOD8(x + MARGIN_LEFT);
  u32 dest;
  if (y <= -sprite->h)
    return;
  if (x >= MAP_W)
    return;
  if (x + sprite->w < 8)
    return;

  if (x < 0 || x + sprite->w >= MAP_W + 8) {
    if (x < -32) {
      // skip 2 bytes
      skip_w = 10;
      x += 40;
      clip_ofs += 10;
      clip_w -= 40;
    } else if (x < -24) {
      // skip 2 bytes
      skip_w = 8;
      x += 32;
      clip_ofs += 8;
      clip_w -= 32;
    } else if (x < -16) {
      // skip 2 bytes
      skip_w = 6;
      x += 24;
      clip_ofs += 6;
      clip_w -= 24;
    } else if (x < -8) {
      // skip 2 bytes
      skip_w = 4;
      x += 16;
      clip_ofs += 4;
      clip_w -= 16;
    } else if (x < 0) {
      // skip 1 byte
      skip_w = 2;
      x += 8;
      clip_ofs += 2;
      clip_w -= 8;
    } else if (x + sprite->w >= MAP_W + 40) {
      skip_w = 10;
      clip_w -= 40;
    } else if (x + sprite->w >= MAP_W + 32) {
      skip_w = 8;
      clip_w -= 32;
    } else if (x + sprite->w >= MAP_W + 24) {
      skip_w = 6;
      clip_w -= 24;
    } else if (x + sprite->w >= MAP_W + 16) {
      skip_w = 4;
      clip_w -= 16;
    } else if (x + sprite->w >= MAP_W + 8) {
      skip_w = 2;
      clip_w -= 8;
    }
  }

  if (y < 0) {
    dest = ega_addr(draw_page, x + MARGIN_LEFT, MARGIN_TOP);
    clip_ofs += ((s16)sprite->w) * (-y) / 4;
    clip_h = (s16)sprite->h + (s16)y;
    scratch_dirty(draw_page, x + MARGIN_LEFT, MARGIN_TOP, clip_w, clip_h,
                  sprite->planes);
  } else {
    scratch_dirty(draw_page, x + MARGIN_LEFT, y + MARGIN_TOP, clip_w,
                  sprite->h, sprite->planes);
    dest = ega_addr(draw_page, x + MARGIN_LEFT, y + MARGIN_TOP);
  }
  if (skip_w) {
    ega_read_plane(WRITE_PLANE0);
    ega_write_mask(WRITE_MASK0);
    ega_sprite_clip(dest, clip_w, clip_h,
                    cel_data(sprite, cel, shift, 0) + clip_ofs, skip_w);
    ega_read_plane(WRITE_PLANE1);
    ega_write_mask(WRITE_MASK1);
    ega_sprite_clip(dest, clip_w, clip_h,
                    cel_data(sprite, cel, shift, 1) + clip_ofs, skip_w);
    if (sprite->planes == 3) {
      ega_read_plane(WRITE_PLANE2);
      ega_write_mask(WRITE_MASK2);
      ega_sprite_clip(dest, clip_w, clip_h,
                      cel_data(sprite, cel, shift, 2) + clip_ofs, skip_w);
    }
  } else {
    ega_read_plane(WRITE_PLANE0);
    ega_write_mask(WRITE_MASK0);
    ega_sprite(dest, clip_w, clip_h,
               cel_data(sprite, cel, shift, 0) + clip_ofs);
    ega_read_plane(WRITE_PLANE1);
    ega_write_mask(WRITE_MASK1);
    ega_sprite(dest, clip_w, clip_h,
               cel_data(sprite, cel, shift, 1) + clip_ofs);
    if (sprite->planes == 3) {
      ega_read_plane(WRITE_PLANE2);
      ega_write_mask(WRITE_MASK2);
      ega_sprite(dest, clip_w, clip_h,
                 cel_data(sprite, cel, shift, 2) + clip_ofs);
    }
  }
}

void video_bg_sprite(u16 x, u16 y, Sprite *sprite, u8 cel) {
  scratch_dirty(0, x, y, sprite->w, sprite->h, sprite->planes);
  scratch_dirty(1, x, y, sprite->w, sprite->h, sprite->planes);

  u32 dest = (u32)base.data + ega_ofs(x, y);
  u8 h = y + sprite->h > HEIGHT ? (HEIGHT - y) : sprite->h;
  ega_sprite(dest, sprite->w, h, cel_data(sprite, cel, MOD8(x), 0));
  dest += base.plane_size;
  ega_sprite(dest, sprite->w, h, cel_data(sprite, cel, MOD8(x), 1));
}

void video_bg_image(u16 x, u16 y, Image *img) {
  scratch_dirty(0, x, y, img->w, img->h, 2);
  scratch_dirty(1, x, y, img->w, img->h, 2);

  u32 dest = (u32)base.data + ega_ofs(x, y);
  ega_write(dest, (u32)img->data, img->w, img->h);
  dest += base.plane_size;
  ega_write(dest, (u32)img->data + img->plane_size, img->w, img->h);
}

void video_image_slice(u16 x, u16 y, u16 sx, u16 sy, u16 w, u16 h, Image *image) {
  u32 src = (u32)image->data + ega_ofs(sx, sy);
  u32 dest = ega_addr(draw_page, x, y);
  ega_write_mask(WRITE_MASK0);
  ega_copy((u32)src, (u32)dest, w, h);
  ega_write_mask(WRITE_MASK1);
  ega_copy((u32)src + image->plane_size, (u32)dest, w, h);
}

void video_grab_bg(u16 x, u16 y, Image *image) {
  u32 src = (u32)base.data + ega_ofs(x, y);
  ega_read(src, (u32)image->data, image->w, image->h);
  ega_read(src + base.plane_size, (u32)image->data + image->plane_size,
           image->w, image->h);
}

void video_swap() {
  ega_flip(draw_page);

  draw_page = 1 - draw_page;
}

static void video_copy(u32 ofs, u16 w, u16 h) {
  u8 other_page = 1 - draw_page;
  ega_read_plane(WRITE_PLANE0);
  ega_write_mask(WRITE_MASK0);
  ega_copy((u32)pages[draw_page] + ofs, (u32)pages[other_page] + ofs, w, h);
  ega_read_plane(WRITE_PLANE1);
  ega_write_mask(WRITE_MASK1);
  ega_copy((u32)pages[draw_page] + ofs, (u32)pages[other_page] + ofs, w, h);
  ega_read_plane(WRITE_PLANE2);
  ega_write_mask(WRITE_MASK2);
  ega_copy((u32)pages[draw_page] + ofs, (u32)pages[other_page] + ofs, w, h);
}

void video_prefade() {
  u8 other_page = 1 - draw_page;
  ega_write_mask(WRITE_MASK0 | WRITE_MASK1 | WRITE_MASK2 | WRITE_MASK3);
  ega_fill(ega_addr(other_page, MARGIN_LEFT, MARGIN_TOP), TILES_W * TILE_W,
           TILES_H * TILE_H, 0);
}

void video_fadein() {
  // new frame is in current back buffer
  timer_wait(20);
  for (int w = 1; w <= TILES_W; w++) {
    // horiz span
    if (w <= TILES_H) {
      u32 ofs = ega_ofs(MARGIN_LEFT, HEIGHT - MARGIN_TOP - w * TILE_H);
      video_copy(ofs, w * TILE_W, TILE_H);
    }
    // vert span
    s16 start = HEIGHT - MARGIN_TOP - w * TILE_H;
    s16 height = w * TILE_H;
    if (start < MARGIN_TOP) {
      start = MARGIN_TOP;
      height = HEIGHT - MARGIN_TOP * 2;
    }
    u32 ofs = ega_ofs(MARGIN_LEFT + TILE_W * w, start);
    video_copy(ofs, TILE_W, height);
    ega_vsync();
    ega_vsync();
  }
}

void video_bg_clear() {
  memset(base.data, 0, WIDTH * HEIGHT / 8);
  memset(base.data + base.plane_size, 0, WIDTH * HEIGHT / 8);
  memset(base.data + base.plane_size * 2, 0, WIDTH * HEIGHT / 8);
  base.planes = 2;
  video_dirty(0, 0, WIDTH, HEIGHT, 3);
}

void video_bg_tile(u16 x, u16 y, u8 *plane0, u8 *plane1) {
  u32 ofs = ega_ofs(x, y);
  ega_copy((u32)plane0, (u32)base.data + ofs, TILE_W, TILE_H);
  ega_copy((u32)plane1, (u32)base.data + base.plane_size + ofs, TILE_W,
           TILE_H);
}

void video_title() {
  io_load("TITLE0.IMZ", base.data, SCREEN_SIZE);
  io_load("TITLE1.IMZ", base.data + SCREEN_SIZE, SCREEN_SIZE);
  io_load("TITLE2.IMZ", base.data + SCREEN_SIZE * 2, SCREEN_SIZE);
  base.planes = 3;
  video_dirty(0, 0, WIDTH, HEIGHT, 3);
}

void video_clear() {
  ega_write_mask(WRITE_MASK0 | WRITE_MASK1 | WRITE_MASK2 | WRITE_MASK3);
  ega_clear(draw_page, 0);
}

void video_restore() {
  ega_write_mask(WRITE_MASK0);
  scratch_restore(draw_page, draw_page, base.data, 0);
  ega_write_mask(WRITE_MASK1);
  scratch_restore(draw_page, draw_page, base.data + base.plane_size, 1);
  ega_write_mask(WRITE_MASK2);
  if (base.planes > 2)
    scratch_restore(draw_page, draw_page, base.data + base.plane_size * 2, 2);
  else
    scratch_restore(draw_page, draw_page, NULL, 2);
  scratch_clear(draw_page);
}

void video_bg_string(u16 x, u16 y, const char *text, u8 c) {
  u16 w = 0, h = 0;
  ega_string_wh8(text, font, &w, &h);
  scratch_dirty(0, x, y, w, h, 2);
  scratch_dirty(1, x, y, w, h, 2);
  u32 dest = (u32)base.data + ega_ofs(x, y);
  if (c & 1) {
    ega_string(dest, MOD8(x), text, font);
  }
  dest += base.plane_size;
  if (c & 2) {
    ega_string(dest, MOD8(x), text, font);
  }
}

void video_string_r(u16 x, u16 y, const char *text, u8 c) {
  u16 w, h;
  ega_string_wh(text, font, &w, &h);
  video_string(x - w, y, text, c);
}

void video_string_c(u16 x, u16 y, const char *text, u8 c) {
  u16 w, h;
  ega_string_wh(text, font, &w, &h);
  video_string(x - w / 2, y, text, c);
}

void video_string(u16 x, u16 y, const char *text, u8 c) {
  u32 dest = ega_addr(draw_page, x, y);
  if (c & 1) {
    ega_read_plane(WRITE_PLANE0);
    ega_write_mask(WRITE_MASK0);
    ega_string(dest, MOD8(x), text, font);
  }
  if (c & 2) {
    ega_read_plane(WRITE_PLANE1);
    ega_write_mask(WRITE_MASK1);
    ega_string(dest, MOD8(x), text, font);
  }
}

static void video_draw_frame(u32 base, u16 x, u16 y, u16 w, u16 h) {
  u32 dest = base + ega_ofs(x, y);

  w >>= 3;
  h >>= 3;

  ega_sprite(dest, 8, 8, cel_data(&frame_s, 0, 0, 0));
  ega_sprite(dest + SCREEN_SIZE, 8, 8, cel_data(&frame_s, 0, 0, 1));
  ega_sprite(dest + 2 * SCREEN_SIZE, 8, 8, cel_data(&frame_s, 0, 0, 2));
  ega_sprite(dest + w - 1, 8, 8, cel_data(&frame_s, 2, 0, 0));
  ega_sprite(dest + WIDTH * (h - 1), 8, 8, cel_data(&frame_s, 5, 0, 0));
  ega_sprite(dest + w - 1 + WIDTH * (h - 1), 8, 8,
             cel_data(&frame_s, 7, 0, 0));
  ega_sprite(dest + SCREEN_SIZE + w - 1 + WIDTH * (h - 1), 8, 8,
             cel_data(&frame_s, 7, 0, 1));
  ega_sprite(dest + (2 * SCREEN_SIZE) + w - 1 + WIDTH * (h - 1), 8, 8,
             cel_data(&frame_s, 7, 0, 2));
  for (int i = 1; i < w - 1; i++) {
    ega_sprite(dest + i, 8, 8, cel_data(&frame_s, 1, 0, 0));
    ega_sprite(dest + WIDTH * (h - 1) + i, 8, 8, cel_data(&frame_s, 6, 0, 0));
  }
  for (int i = 1; i < h - 1; i++) {
    ega_sprite(dest + WIDTH * i, 8, 8, cel_data(&frame_s, 3, 0, 0));
    ega_sprite(dest + WIDTH * i + w - 1, 8, 8, cel_data(&frame_s, 4, 0, 0));
  }
}

// pre-render frame if necessary
static void video_render_frame(u16 w, u16 h) {
  if (frame_w == w && frame_h == h)
    return;

  frame_w = w;
  frame_h = h;
  ega_fill((u32)frame.data, w, h, 0);
  ega_fill((u32)frame.data + frame.plane_size, w, h, 0);
  ega_fill((u32)frame.data + 2 * frame.plane_size, w, h, 0);
  video_draw_frame((u32)frame.data, 0, 0, w, h);
}

void video_message(u16 w, u16 h, const char *text) {
  u16 x = (WIDTH - w) / 2;
  u16 y = (HEIGHT - h) / 2;
  video_frame(x, y, w, h);
  video_string_c(WIDTH / 2, HEIGHT / 2 - 6 + 2, text, 1);
}

void video_frame(u16 x, u16 y, u16 w, u16 h) {
  u32 src = (u32)frame.data;
  u32 dest = ega_addr(draw_page, x, y);
  ASSERT(x % 8 == 0);
  ASSERT(w % 8 == 0);
  ASSERT(h % 8 == 0);
  video_render_frame(w, h);
  ega_write_mask(WRITE_MASK0);
  ega_copy(src, dest, frame_w, frame_h);
  ega_write_mask(WRITE_MASK1);
  ega_copy(src + frame.plane_size, dest, frame_w, frame_h);
  ega_write_mask(WRITE_MASK2);
  ega_copy(src + frame.plane_size * 2, dest, frame_w, frame_h);
  video_dirty(x, y, frame_w, frame_h, 3);
}

void video_dirty(u16 x, u16 y, u16 w, u16 h, u8 planes) {
  if (x == 0 && y == 0 && w == WIDTH && h == HEIGHT) {
    scratch_clear(0);
    scratch_clear(1);
  }
  scratch_dirty(0, x, y, w, h, planes);
  scratch_dirty(1, x, y, w, h, planes);
}
