/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <i86.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "UTILS.H"

static u16 rnd_state;
static u32 dos_allocs, dos_free_start, xtd_allocs, xtd_free_start;

u32 get_free_xtd() {
  u32 mem_buf[12];
  union REGS regs;
  regs.w.ax = 0x500;
  regs.x.edi = (u32)mem_buf;
  int386(0x31, &regs, &regs);
  return mem_buf[0];
}

static u32 get_free_dos() {
  union REGS regs;
  regs.w.ax = 0x4800u;
  regs.w.bx = 0xFFFFu;
  int386(0x21, &regs, &regs);
  return regs.w.bx * 16;
}

void utils_init() {
  rnd_state = (u16)time(NULL);
  xtd_free_start = get_free_xtd();
  dos_free_start = get_free_dos();
}

void utils_end() {
#ifdef DEBUG
  u32 xtd_free_end = get_free_xtd();
  u32 dos_free_end = get_free_dos();
  printf(
      "Start free  = %9d bytes\n"
      "End free    = %9d bytes\n"
      "Total alloc = %9d bytes\n",
      xtd_free_start + dos_free_start, xtd_free_end + dos_free_end,
      xtd_allocs + dos_allocs);
#endif
}

static inline u16 xorshift16() {
  rnd_state ^= rnd_state << 7;
  rnd_state ^= rnd_state >> 9;
  rnd_state ^= rnd_state << 8;
  return rnd_state;
}

u16 random(u16 range) {
  return (u16)(((u32)xorshift16() * (u32)range) >> 16);
}

u16 random_bit() {
  return xorshift16() & 1;
}

// allocate DOS memory
static u8 *malloc_dos(u32 size) {
  if (size & 15)
    size += (16 - (size & 15));
  u16 psize = size / 16;
  union REGS regs;
  regs.w.ax = 0x0100;
  regs.w.bx = psize;
  int386(0x31, &regs, &regs);
  if (regs.x.cflag) {
    fatal("Not enough memory!");
    return NULL;
  }

  // don't need to use selector in flat mode, just convert segment to linear
  u8 *ptr = (u8 *)((regs.w.ax) << 4);
  dos_allocs += size;
  return ptr;
}

// allocate extended memory
static u8 *malloc_xtd(u32 size) {
  union REGS regs;
  regs.w.ax = 0x0501;
  regs.w.bx = size >> 16;
  regs.w.cx = size & 0xFFFF;
  int386(0x31, &regs, &regs);
  if (regs.x.cflag) {
    return NULL;
  }
  u8 *p = (u8 *)((regs.w.bx << 16) + regs.w.cx);
  xtd_allocs += size;
  return p;
}

// DPMI server will free all extended and DOS memory we allocated for us
// that's ok since we only allocate everything once
u8 *get_mem(u32 size) {
  u8 *p = malloc_xtd(size);
  if (p == NULL) {
    p = malloc_dos(size);
  }
#ifdef DEBUG
  memset(p, 0xcd, size);
#endif
  return p;
}
