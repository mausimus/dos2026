/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <conio.h>
#include <dos.h>
#include <i86.h>

#include "AUDIO.H"
#include "COMMON.H"
#include "GAME.H"
#include "TIMER.H"

#define TIMER_BASE 1193182l
#define FREQ_DIV 560
#define TIMER_CNT (FREQ_DIV / TPS)

#define LOBYTE(w) ((u8)(w))
#define HIBYTE(w) ((u8)(((u16)(w) >> 8) & 0xFF))

static int_handler org_handler;
static volatile u32 timer_ticks;
static volatile u32 org_ticks;
static volatile u32 org_counter;
static u32 timer_step;
static u16 timer_cnt = TIMER_CNT;

static void __interrupt timer_isr() {
  audio_tick();

  if (timer_cnt-- == 0) {
    timer_cnt = TIMER_CNT;
    timer_ticks++;

    // logic ticks
    if (game.state == Running)
      game.target++;
  }

  // old interrupt
  org_counter += timer_step;
  if (org_counter > 0xffff) {
    org_counter &= 0xffff;
    org_ticks++;
    _chain_intr(org_handler);
  } else {
    outp(0x20, 0x20);
  }
}

void timer_init() {
  org_handler = _dos_getvect(8);
  timer_step = TIMER_BASE / FREQ_DIV;
  _dos_setvect(8, timer_isr);
  outp(0x43, 0x36);
  outp(0x40, LOBYTE(timer_step));
  outp(0x40, HIBYTE(timer_step));
}

void timer_wait(u16 t) {
  u32 target_ticks = timer_ticks + t;
  while (timer_ticks < target_ticks);
}

u32 get_ticks() {
  return timer_ticks;
}

void timer_end() {
  if (org_handler) {
    outp(0x43, 0x36);
    outp(0x40, 0xff);
    outp(0x40, 0xff);
    _dos_setvect(8, org_handler);
  }
}
