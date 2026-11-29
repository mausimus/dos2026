/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include "EGAVGA.H"
#include "SCRATCH.H"

#define SCRATCH_RECTS 50

typedef struct {
  u16 x;
  u16 y;
  u16 w;
  u16 h;
  u8 planes;
} scratch_rect;

typedef struct {
  u8 page_no;
  u8 num_rects;
  scratch_rect rects[SCRATCH_RECTS];
} scratch_page;

static scratch_page spages[2];

void scratch_init() {
  spages[0].page_no = 0;
  spages[0].num_rects = 0;
  spages[1].page_no = 1;
  spages[1].num_rects = 0;
}

void scratch_dirty(u8 draw_page, u16 x, u16 y, u16 w, u16 h, u8 planes) {
  ASSERT(spages[draw_page].num_rects < SCRATCH_RECTS)
  scratch_rect *rect = spages[draw_page].rects + spages[draw_page].num_rects;
  rect->x = x;
  rect->y = y;
  rect->w = w;
  rect->h = h;
  rect->planes = planes;
  spages[draw_page].num_rects++;
}

void scratch_restore(u8 draw_page, u8 screen_page, u8 *image, u8 plane) {
  scratch_rect *rect = spages[draw_page].rects;
  for (u8 r = 0; r < spages[draw_page].num_rects; r++) {
    if (rect->planes > plane) {
      if (image)
        ega_image_box(screen_page, rect->x, rect->y, rect->w, rect->h, image);
      else
        ega_fill(ega_addr(screen_page, rect->x, rect->y), rect->w, rect->h,
                 0);
    }
    rect++;
  }
}

void scratch_clear(u8 draw_page) {
  spages[draw_page].num_rects = 0;
}
