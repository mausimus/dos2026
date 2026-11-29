/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include "ASSETS.H"
#include "COMMON.H"
#include "PLAYER.H"
#include "VENDOR.H"

// lookup tables
#define TILE_CX(x) tile_cx[x]
#define TILE_CY(y) tile_cy[y]
#define TILE_AT_X(x) tile_at_x[x]
#define TILE_AT_Y(y) tile_at_y[y]
#define F_COORD(x) ((x) << 6)
#define F_WIDTH ((TILES_W * TILE_W) << 6)

// bowl location
#define EXIT_TX 1
#define EXIT_TY 16
#define EXIT_CX (TILE_CX(EXIT_TX))
#define EXIT_CY (TILE_CY(EXIT_TY))
#define EXIT_D 2

// player speed
#define ACC_X 16
#define ACC_Y (ACC_X * 2 / 3)
#define DEC_X 8
#define DEC_Y (DEC_X * 2 / 3)
#define MAX_VX 96
#define MAX_VY (MAX_VX * 2 / 3)
#define MAX_VX_F 72
#define MAX_VY_F (MAX_VX_F * 2 / 3)

// key game parameters
#define MAX_FISH 8
#define WIN_FISH 9
#define MAX_VENDORS 12
#define NUM_FISH 6
#define MOUSE (NUM_FISH + 1)
#define NUM_MAPS 4
#define FX_TIME (TPS / 15)
#define STARTING_MAP 1
#define STARTING_LIVES 9
#define VENDOR_PICK_CONE 5
#define VENDOR_CARRY_CONE 3
#define TRACK_START_CONE 3
#define TRACK_END_CONE 5
#define PICK_Y 4
#define PICK_X 8

typedef struct {
  s16 x;
  s16 y;
  u8 value;
  s8 yofs;
} Fish;

typedef enum {
  Running = 0,
  Paused = 1,
  LevelCompleted = 2,
  Caught = 3,
  GameOver = 4,
  GameWon = 5,
  Starting = 6,
  Quitting = 7
} GameState;

typedef struct {
  u8 level;
  u8 lives;
  u16 num_fishes;
  u16 num_alerts;
  u16 level_take;
  u16 time_bonus;
  u16 stealth_bonus;
  u16 lives_bonus;
  u32 ticks;
  u32 target;
  u16 score;
  u32 dialog_ticks;
  bool new_level;
  GameState state;
} Game;

extern Player player;
extern Vendor vendors[MAX_VENDORS];
extern Vendor *vendors_end;
extern Mouse mouse;
extern Fish fishes[MAX_FISH];
extern Game game;
extern FX fx;

extern u16 tile_cx[TILES_W + 1];
extern u16 tile_cy[TILES_H + 1];
extern u8 tile_at_x[MAP_W + 1];
extern u8 tile_at_y[MAP_H + 1];

// navigation
bool tile_blocked(u16 tx, u16 ty);
bool can_move(Object *object, s16 x, s16 y);
u8 nav_dirs(u8 sx, u8 sy, u8 dx, u8 dy);

void game_init();
void game_new();
void game_level(u8 map, bool entry);

void draw_object(Object *object);
void draw_fish(Fish *fish);
void draw_take(u8 count);
void draw_score(u16 score);

void update_fishes();
void start_fx(s16 x, s16 y, u8 type);
void update_fx();
