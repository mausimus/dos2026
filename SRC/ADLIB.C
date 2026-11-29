/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <conio.h>

#include "ADLIB.H"
#include "AUDIO.H"

#define ADLIB_ADDRESS 0x388
#define ADLIB_DATA 0x389

void adlib_init(u8 chip) {
  u8 i, slot1, slot2;
  int j;
  static u8 slots[9][2] = {{0, 3},  {1, 4},   {2, 5},   {6, 9},  {7, 10},
                           {8, 11}, {12, 15}, {13, 16}, {14, 17}};
  static u8 ofs[18] = {0,  1,  2,  3,  4,  5,  8,  9,  10,
                       11, 12, 13, 16, 17, 18, 19, 20, 21};

  adlib_out(chip, 1, 0x20);
  adlib_out(chip, 8, 0);
  adlib_out(chip, 0xBD, 0);

  for (i = 0; i < 9; i++) {
    slot1 = ofs[slots[i][0]];
    slot2 = ofs[slots[i][1]];

    adlib_out(chip, 0xB0 + i, 0);
    adlib_out(chip, 0xA0 + i, 0);
    adlib_out(chip, 0xE0 + slot1, 0);
    adlib_out(chip, 0xE0 + slot2, 0);
    adlib_out(chip, 0x60 + slot1, 0xff);
    adlib_out(chip, 0x60 + slot2, 0xff);
    adlib_out(chip, 0x80 + slot1, 0xff);
    adlib_out(chip, 0x80 + slot2, 0xff);
    adlib_out(chip, 0x40 + slot1, 0xff);
    adlib_out(chip, 0x40 + slot2, 0xff);
  }
  for (j = 0; j < 0xf5; j++) {
    adlib_out(chip, j, 0);
  }

  adlib_out(chip, 0x01, 0x20);
}

bool adlib_opl3() {
  return (inp(ADLIB_ADDRESS) & 6) == 0;
}

void adlib_out(u8 chip, u8 reg, u8 value) {
  u16 adlib_addr = ADLIB_ADDRESS;
  u16 adlib_data = ADLIB_DATA;
  if (opl3) {
    if (chip) {
      adlib_addr += 2;
      adlib_data += 2;
    }
    __asm {
      mov al, reg
      mov dx, adlib_addr
      out dx, al
      in al, dx
      mov al, value
      mov dx, adlib_data
      out dx, al
      mov dx, adlib_addr
      in al, dx
      in al, dx
    }
  } else {
    __asm {
      mov al, reg
      mov dx, adlib_addr
      out dx, al
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      mov al, value
      mov dx, adlib_data
      out dx, al
      mov dx, adlib_addr
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
      in al, dx
    }
  }
}
