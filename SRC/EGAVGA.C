/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <conio.h>
#include <dos.h>
#include <string.h>

#include "EGAVGA.H"
#include "IO.H"

#define SC_INDEX 0x3C4
#define SC_DATA 0x3C5
#define GC_INDEX 0x3CE
#define GC_DATA 0x3CF
#define CRTC_INDEX 0x3D4
#define CRTC_DATA 0x3D5
#define FC_IS 0x3DA

u8 *pages[2] = {(u8 *)0xa0000, (u8 *)0xa8000};

static u8 org_mode;

static u32 vga_col(u8 r, u8 g, u8 b) {
  if (r < 253)
    r += 2;
  if (g < 253)
    g += 2;
  if (b < 253)
    b += 2;
  return ((b << 16) + (g << 8) + r);
}

void ega_gfx(bool ega) {
  union REGS regs;
  regs.h.ah = 0x12;
  regs.h.bl = 0x10;
  int386(0x10, &regs, &regs);
  if (regs.h.bl > 4)
    fatal("EGA/VGA video card not found!\n");
  if (regs.h.bl < 3)
    fatal("Not enough video RAM, a 256K card is required!\n");

  // remember original text mode
  regs.w.ax = 0x0f00;
  int386(0x10, &regs, &regs);
  org_mode = regs.h.al;

  // check for VGA
  regs.w.ax = 0x1a00;
  int386(0x10, &regs, &regs);
  bool vga = (regs.h.al == 0x1a);

  // EGA/VGA 640x350x16x2
  regs.w.ax = 0x0010;
  int386(0x10, &regs, &regs);
  if (!ega && vga) {
    // use VGA palette
    vga_set_color(0, vga_col(0x18, 0x09, 0x09));
    vga_set_color(1, vga_col(0x6d, 0x39, 0x3d));
    vga_set_color(2, vga_col(0x35, 0x3d, 0x3d));
    vga_set_color(3, vga_col(0x98, 0x94, 0x87));
    vga_set_color(5, vga_col(0xcd, 0xc3, 0xba));
  } else {
    // use EGA palette
    ega_set_color(0, 0);
    ega_set_color(1, 20);
    ega_set_color(2, 56);
    ega_set_color(3, 7);
    ega_set_color(5, 63);
  }
}

static void ega_page(u8 p) {
  if (p)
    outpw(CRTC_INDEX, 0x800cu);  // show second page
  else
    outpw(CRTC_INDEX, 0x000cu);  // show first page
}

void ega_text() {
  union REGS regs;
  // restore original video mode
  if (org_mode) {
    regs.h.ah = 0;
    regs.h.al = org_mode;
    int386(0x10, &regs, &regs);
  }
  ega_page(0);
  // move cursor down
  regs.h.ah = 2;
  regs.h.bh = 0;
  regs.h.dh = 13;
  regs.h.dl = 0;
  int386(0x10, &regs, &regs);
  // show end plaque
  io_load("END.BIN", (u8 *)0xB8000, END_SIZE);
}

void ega_flip(u8 p) {
  while (inp(0x3DA) & 0x08);  // if we're in vsync, wait until display
  // flip page while in display (EGA latches page address at start of vsync)
  ega_page(p);
  // wait until display ends and vsync begins
  while (!(inp(0x3DA) & 0x08));
  // the new page is now latched
}

void ega_vsync() {
  while (inp(0x3DA) & 0x08);
  while (!(inp(0x3DA) & 0x08));
}

void ega_clear(u8 p, u8 c) {
  memset(pages[p], c ? 0xFF : 0, HEIGHT * WIDTH / 8);
}

void ega_image_box(u8 p, u16 x, u16 y, u16 w, u16 h, u8 *image) {
  u8 *src = image + ega_ofs(x, y);
  u8 *dest = (u8 *)ega_addr(p, x, y);
  ega_copy((u32)src, (u32)dest, w, h);
}

void ega_write_mask(u8 mask) {
  outpw(SC_INDEX, (((u16)mask) << 8) | 0x02);
}

void ega_read_plane(u8 plane) {
  outpw(GC_INDEX, (((u16)plane) << 8) | 0x04);
}
