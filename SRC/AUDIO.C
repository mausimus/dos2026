/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <conio.h>
#include <dos.h>
#include <stdio.h>

#include "ADLIB.H"
#include "AUDIO.H"
#include "COMMON.H"
#include "IO.H"
#include "UTILS.H"

typedef struct {
  u8 reg;
  u8 data;
  u16 delay;
} AdLibCmd;

typedef struct {
  AdLibCmd *start;
  AdLibCmd *end;
  AdLibCmd *curr;
  u32 time_cnt;
  u32 next_cnt;
  bool loop;
} AdLibSong;

bool opl3;

static AdLibSong musics[NUM_MUSIC];
static AdLibSong effects[NUM_SFX];
static AdLibSong *channels[2] = {musics, effects};
static bool mute;

static void music_tick(AdLibSong *song, u8 chip) {
  if (song->curr == NULL)
    return;
  song->time_cnt++;
  while (song->time_cnt >= song->next_cnt) {
    AdLibCmd *cmd = song->curr;
    u8 d = cmd->data;
    u8 reg = cmd->reg;
    adlib_out(chip, reg, d);

    // move to next command
    if (song->curr == song->end) {
      song->time_cnt = 0;
      song->next_cnt = 0;
      if (song->loop) {
        song->curr = song->start;
      } else {
        song->curr = NULL;
      }
      return;
    } else {
      song->next_cnt += cmd->delay;
      song->curr++;
    }
  }
}

void audio_tick() {
  music_tick(channels[0], 0);
  music_tick(channels[1], 1);
}

static void audio_load(AdLibSong *song, const char *filename) {
  u32 len = io_len(filename);
  song->start = (AdLibCmd *)get_mem(len);
  io_load(filename, song->start, len);
  song->end = song->start + (len / sizeof(AdLibCmd)) - 1;
  song->time_cnt = 0;
  song->next_cnt = 0;
  song->loop = false;
  song->curr = NULL;
}

void audio_init(bool opl2) {
  opl3 = !opl2 && adlib_opl3();

  audio_load(musics + MUSIC_MAIN, "MUSIC.IMF");
  musics[0].loop = true;
  audio_load(musics + MUSIC_WIN, "WIN.IMF");
  audio_load(musics + MUSIC_GAMEOVER, "GAMEOVER.IMF");
  audio_load(musics + MUSIC_CAUGHT, "CAUGHT.IMF");
  audio_load(musics + MUSIC_LEVEL, "LEVEL.IMF");

  if (opl3) {
    audio_load(effects + SFX_ALERT, "ALERT.IMF");
    audio_load(effects + SFX_DROP, "DROP.IMF");
    audio_load(effects + SFX_PICKUP, "PICKUP.IMF");
    audio_load(effects + SFX_POINTS, "POINTS.IMF");
    audio_load(effects + SFX_SQUEAK, "SQUEAK.IMF");
  } else {
    audio_load(effects + SFX_ALERT, "ALERT2.IMF");
    audio_load(effects + SFX_DROP, "PICKUP2.IMF");
    audio_load(effects + SFX_PICKUP, "PICKUP2.IMF");
    audio_load(effects + SFX_POINTS, "POINTS2.IMF");
    audio_load(effects + SFX_SQUEAK, "SQUEAK2.IMF");
  }

  adlib_init(0);
  if (opl3) {
    adlib_init(1);
    adlib_out(1, 5, 1);  // enable OPL3 mode
  }
}

void audio_end() {
  adlib_init(0);
  if (opl3) {
    adlib_init(1);
  }
}

static void audio_play(AdLibSong *song, u8 chip) {
  song->time_cnt = 0;
  song->next_cnt = 0;
  if (!mute || song != musics + MUSIC_MAIN)
    song->curr = song->start;
  channels[chip] = song;
}

void audio_music(u8 no) {
  AdLibSong *s = musics + no;
  if (channels[0] != s || channels[0]->curr == NULL)
    audio_play(s, 0);
}

void audio_sfx(u8 no) {
  audio_play(effects + no, 1);
}

void audio_toggle() {
  mute = !mute;
  if (mute) {
    channels[0]->curr = NULL;
    adlib_init(0);
  } else if (channels[0]->loop) {
    audio_play(channels[0], 0);
  }
}

