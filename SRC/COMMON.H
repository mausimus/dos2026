/* By a Whisker!
 * Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
 * https://github.com/mausimus/dos2026
 * MIT License
 */

#pragma once

#include <stdbool.h>

#define WIDTH 640
#define HEIGHT 350
#define TPS 70
#define TILE_W 24
#define TILE_H 20
#define TILES_W 26
#define TILES_H 17
#define TILE_STRIDE 32
#define MAP_W (TILES_W * TILE_W)
#define MAP_H (TILES_H * TILE_H)
#define MARGIN_TOP 5
#define MARGIN_LEFT 8
#define NAV_SIZE (TILES_W * TILES_H * TILES_W * TILES_H / 2)

#define EVEN(x) (((x) & 1) == 0)
#define ODD(x) (((x) & 1) != 0)
#define DIV4(x) (((x) & 3) == 0)
#define MOD4(x) ((x) & 3)
#define MOD8(x) ((x) & 7)

//#define DEBUG

#ifdef DEBUG
#define ASSERT(x) assert(x, __FILE__, __LINE__);
#else
#define ASSERT(x) (void)(x);
#endif

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef void __interrupt (*int_handler)(void);

extern void fatal(const char *msg);
extern void assert(bool v, const char *file, int line);
