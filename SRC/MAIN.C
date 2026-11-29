/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#include <conio.h>
#include <dos.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ASSETS.H"
#include "AUDIO.H"
#include "COMMON.H"
#include "GAME.H"
#include "IO.H"
#include "KEYBOARD.H"
#include "LZW.H"
#include "TIMER.H"
#include "UTILS.H"
#include "VIDEO.H"

#define DRAW_LIST_LEN 16

static Object *draw_list[DRAW_LIST_LEN];
static int draw_list_len = 0;
static u32 skipped_frames = 0;

static const char *ranks[5] = {"KITTEN", "STRAY", "VAGABOND", "MASTER",
                               "GHOST"};

static void build_drawlist() {
  draw_list[0] = &player.obj;
  draw_list[1] = &mouse.obj;
  draw_list_len = 2;
  for (Vendor *v = vendors; v < vendors_end; v++) {
    if (v->obj.active)
      draw_list[draw_list_len++] = &v->obj;
  }
}

static void sort_drawlist() {
  for (int i = 1; i < draw_list_len; i++) {
    int j = i - 1;
    Object *key = draw_list[i];
    while (j >= 0 && draw_list[j]->y > key->y) {
      draw_list[j + 1] = draw_list[j];
      j--;
    }
    draw_list[j + 1] = key;
  }
}

static void draw_objects() {
  if (fx.active && fx.type != 2) {
    Sprite *fxs = fx_s + fx.type;
    video_sprite(fx.x - fxs->dx, fx.y - fxs->dy, fxs, fx.cel);
  }
  sort_drawlist();
  for (int v = 0; v < draw_list_len; v++) {
    draw_object(draw_list[v]);
  }
}

static void update_logic(u8 *key) {
  while (game.ticks <= game.target) {
    if (game.state == Running || game.state == Starting) {
      if (game.ticks < game.target)
        skipped_frames++;
      if (game.state == Running) {
        update_player(*key);
        *key = 0;
      }
      update_fishes();
      update_fx();
      for (Vendor *v = vendors; v < vendors_end; v++) {
        update_vendor(v);
      }
      update_mouse(&mouse);
    }

    game.ticks++;
  }
}

static void draw_frame() {
  video_restore();

  for (int f = 0; f < MAX_FISH; f++)
    if (fishes[f].value)
      draw_fish(fishes + f);

  draw_objects();
}

static void draw_crate(u16 y) {
  u16 crate_f = ((get_ticks() - game.dialog_ticks) >> 3);
  if (crate_f > 7)
    crate_f = 7;
  u16 sy = game.level == 3 ? TILE_H : 0;
  u16 sx = game.level == 2 ? (WIDTH / 2) : 0;
  video_image_slice(304, y + 33, sx + (crate_f << 5), sy, 32, TILE_H, &crate);
}

static void restart_game(int map, bool entry) {
  audio_music(MUSIC_MAIN);
  if (entry) {
    video_prefade();
  }
  game_level(map, entry);
  u8 n = 0;
  update_logic(&n);
  build_drawlist();
  draw_frame();
  if (entry)
    video_fadein();
}

static void start_game() {
  game.ticks = 0;
  game.target = 0;
  game.state = Running;
}

static void quit_game() {
  keyboard_end();
  timer_end();
  audio_end();
  video_end();
  utils_end();
  io_end();
}

int main(int argc, char *argv[]) {
  bool opl2 = false, ega = false;
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "/ega") == 0)
      ega = true;
    else if (strcmp(argv[i], "/opl2") == 0)
      opl2 = true;
  }

  io_init();
  utils_init();
  assets_font();
  keyboard_init();
  video_init(ega);
  audio_init(opl2);
  timer_init();

  video_title();
  video_restore();
  video_string_c(320, 335, "Loading...", 3);
  video_dirty(0, 335, 640, 12, 2);
  video_swap();
  assets_load();
  game_init();
  video_restore();
  video_swap();
  timer_wait(20);

  bool restarting = false;
  bool quitting = false;
  bool first = true;

  do {
    audio_music(MUSIC_MAIN);
    if (!first) {
      video_clear();
      video_swap();
      timer_wait(20);
      video_title();
    } else {
      first = false;
    }
    video_restore();
    video_string_c(320, 335, "Press CTRL to Start!", 3);
    video_swap();
    restarting = false;
    quitting = false;

    key_pressed();
    u8 key;
    do {
      key = key_pressed();
      if (key == KEY_ESC || key == KEY_F10) {
        quit_game();
        return 0;
      }
      if (key == KEY_M)
        audio_toggle();
    } while (key != KEY_CTRL);
    key = 0;
    video_clear();
    video_swap();
    game_new();
    restart_game(STARTING_MAP, true);

    GameState prevState = Quitting;
    s8 menu_option = 0;

    while (!quitting && !restarting) {
      if (!key) {
        key = key_pressed();
      }
      if (key == KEY_ESC || key == KEY_F10) {
        if (game.state == Quitting)
          game.state = prevState;
        else {
          prevState = game.state;
          game.state = Quitting;
          menu_option = 0;
        }
        key = 0;
      }

      if (key == KEY_SPACE || key == KEY_P) {
        key = 0;
        if (game.state == Paused)
          game.state = Running;
        else if (game.state == Running)
          game.state = Paused;
      }

      if (key == KEY_M)
        audio_toggle();

#ifdef DEBUG
      if (key == KEY_1) {
        key = 0;
        restart_game(1, true);
        continue;
      }
      if (key == KEY_2) {
        key = 0;
        restart_game(2, true);
        continue;
      }
      if (key == KEY_3) {
        key = 0;
        restart_game(3, true);
        continue;
      }
#endif

      update_logic(&key);
      video_swap();
      draw_frame();
      draw_score(game.score);

      if (game.state != Running) {
        switch (game.state) {
          case Paused:
            video_message(160, 48, "PAUSED");
            break;
          case GameOver:
            video_message(160, 48, "GAME OVER");
            if (key == KEY_CTRL) {
              // start new game
              restarting = true;
            }
            break;
          case GameWon: {
            u16 w = 192 + 16;
            u16 h = 136 + 24 + 24 + 24;
            u16 x = (WIDTH - w) / 2;
            u16 y = (HEIGHT - h) / 2;
            video_frame(x, y, w, h);
            video_string_c(WIDTH / 2, y + 2 + 12, "CONGRATULATIONS!", 1);
            draw_crate(y);
            y += 24;
            video_string(
                x + 12 + 8, y + 2 + 12 * 3,
                "Take\n\nStealth Bonus"
                "\n\nTime Bonus\n\nLives Bonus\n\nFINAL SCORE\n\nRANK",
                1);
            char msg[10];
            sprintf(msg, "%d", game.level_take);
            video_string_r(x + w - 12 - 8, y + 2 + 12 * 3, msg, 1);
            sprintf(msg, "%d", game.stealth_bonus);
            video_string_r(x + w - 12 - 8, y + 2 + 12 * 5, msg, 1);
            sprintf(msg, "%d", game.time_bonus);
            video_string_r(x + w - 12 - 8, y + 2 + 12 * 7, msg, 1);
            sprintf(msg, "%d", game.lives_bonus);
            video_string_r(x + w - 12 - 8, y + 2 + 12 * 9, msg, 1);
            sprintf(msg, "%d", game.score);
            video_string_r(x + w - 12 - 8, y + 2 + 12 * 11, msg, 1);
            if (!((get_ticks() - game.dialog_ticks) & 32)) {
              u8 rank = game.score / 2500;
              if (rank > 4)
                rank = 4;
              video_string_r(x + w - 12 - 8, y + 2 + 12 * 13, ranks[rank], 1);
            }
            if (key == KEY_CTRL) {
              // start new game
              restarting = true;
            }
          } break;
          case LevelCompleted: {
            u16 w = 192 + 16;
            u16 h = 136 + 24;
            u16 x = (WIDTH - w) / 2;
            u16 y = (HEIGHT - h) / 2;
            video_frame(x, y, w, h);
            video_string_c(WIDTH / 2, y + 2 + 12, "LEVEL COMPLETED!", 1);
            draw_crate(y);
            y += 24;
            video_string(x + 12 + 8, y + 2 + 12 * 3,
                         "Take\n\nStealth Bonus"
                         "\n\nTime Bonus\n\nTOTAL SCORE",
                         1);
            char msg[10];
            sprintf(msg, "%d", game.level_take);
            video_string_r(x + w - 12 - 8, y + 2 + 12 * 3, msg, 1);
            sprintf(msg, "%d", game.stealth_bonus);
            video_string_r(x + w - 12 - 8, y + 2 + 12 * 5, msg, 1);
            sprintf(msg, "%d", game.time_bonus);
            video_string_r(x + w - 12 - 8, y + 2 + 12 * 7, msg, 1);
            sprintf(msg, "%d", game.score);
            video_string_r(x + w - 12 - 8, y + 2 + 12 * 9, msg, 1);
            if (key == KEY_CTRL) {
              restart_game(game.level + 1, true);
            }
          } break;
          case Caught: {
            video_message(160, 48, "GOT CAUGHT!!");
            if (key == KEY_CTRL) {
              restart_game(game.level, false);
            }
          } break;
          case Starting: {
            char msg[30];
            if (game.new_level)
              sprintf(msg, "LEVEL %d", game.level);
            else
              sprintf(msg, "Lives left: %d", game.lives);
            video_message(160, 48, msg);
            if (key == KEY_CTRL) {
              start_game();
            }
          } break;
          case Quitting: {
            u16 w = 128;
            u16 h = 80;
            u16 x = (WIDTH - w) / 2;
            u16 y = (HEIGHT - h) / 2;

            video_frame(x, y, w, h);
            video_string(x + 20, y + 2 + 20 - 6, "Resume",
                         menu_option == 0 ? 3 : 1);
            video_string(x + 20, y + 2 + 40 - 6, "Restart",
                         menu_option == 1 ? 3 : 1);
            video_string(x + 20, y + 2 + 60 - 6, "Quit to DOS",
                         menu_option == 2 ? 3 : 1);

            if (key == KEY_DOWN) {
              menu_option++;
              if (menu_option == 3)
                menu_option = 0;
            } else if (key == KEY_UP) {
              menu_option--;
              if (menu_option < 0)
                menu_option = 2;
            } else if (key == KEY_CTRL || key == KEY_ENTER) {
              if (menu_option == 0) {
                game.state = prevState;
              } else if (menu_option == 1) {
                restarting = true;
              } else if (menu_option == 2) {
                quitting = true;
              }
            }
          } break;
        }
        key = 0;
      }
    }
  } while (!quitting);

  quit_game();
#ifdef DEBUG
  printf("Skipped frames: %d\n", skipped_frames);
  printf("Max LZW size = %d\n", max_data_len);
#endif
  return 0;
}

void fatal(const char *msg) {
  quit_game();
  printf("ERROR: %s\n", msg);
  abort();
}

void assert(bool v, const char *file, int line) {
  if (!v) {
    char msg[200];
    snprintf(msg, 200, "Assertion failed: %s line %d", file, line);
    fatal(msg);
  }
}
