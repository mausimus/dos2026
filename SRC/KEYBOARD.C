/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <conio.h>
#include <dos.h>
#include <i86.h>

#include "COMMON.H"
#include "KEYBOARD.H"

volatile u8 key_state[128];
static volatile u8 last_key;

static int_handler org_handler;

static void __interrupt keyboard_isr() {
  // read scancode
  u8 sc = inp(0x60);
  // skip extended scancodes
  if (sc != 0xe0) {
    if (sc & 0x80) {
      // key up
      key_state[sc & 0x7f] = 0;
    } else {
      // key down
      key_state[sc] = 1;
      last_key = sc;
    }
  }
  outp(0x20, 0x20);
}

void keyboard_init() {
  org_handler = _dos_getvect(9);
  _dos_setvect(9, keyboard_isr);
}

void keyboard_end() {
  if (org_handler)
    _dos_setvect(9, org_handler);
}

// for action keys
u8 key_pressed() {
  _disable();
  u8 sc = last_key;
  last_key = 0;
  _enable();
  return sc;
}

void any_key()
{
  while(!key_pressed());
}
