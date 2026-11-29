/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

#define KEY_LEFT 0x4b
#define KEY_RIGHT 0x4d
#define KEY_UP 0x48
#define KEY_DOWN 0x50
#define KEY_ESC 0x01
#define KEY_SPACE 0x39
#define KEY_CTRL 0x1d
#define KEY_ENTER 0x1c
#define KEY_TAB 0x0f
#define KEY_F1 0x3b
#define KEY_F10 0x44
#define KEY_1 0x02
#define KEY_2 0x03
#define KEY_3 0x04
#define KEY_0 0x0B
#define KEY_P 0x19
#define KEY_M 0x32

// for held keys
extern volatile u8 key_state[128];

void keyboard_init();
void keyboard_end();

// for action keys
u8 key_pressed();

void any_key();
