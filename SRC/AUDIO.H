/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "COMMON.H"

#define SFX_ALERT 0
#define SFX_POINTS 1
#define SFX_PICKUP 2
#define SFX_DROP 3
#define SFX_SQUEAK 4
#define NUM_SFX 5

#define MUSIC_MAIN 0
#define MUSIC_WIN 1
#define MUSIC_LEVEL 2
#define MUSIC_CAUGHT 3
#define MUSIC_GAMEOVER 4
#define NUM_MUSIC 5

extern bool opl3;

void audio_init(bool opl2);
void audio_end();
void audio_sfx(u8 no);
void audio_music(u8 no);
void audio_toggle();

void audio_tick();
