/* By a Whisker!
* Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
* https://github.com/mausimus/dos2026
* MIT License
*/

// replaces direct hardware access with SDL so the game can be run
// natively on Windows (32-bit)

#include "COMMON.H"
#include "EGAVGA.H"
#include "GAME.H"
#include "TIMER.H"
#include "UTILS.H"
#include "KEYBOARD.H"

#include <SDL3/SDL.h>

#define EGA_FRAME_TIME (1000 / 70)

static Uint64 prev_ticks = 0;
static Uint64 running_ticks = 0;
static Uint64 last_frame = 0;

// UTILS

void utils_init()
{
	SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS);
	SDL_srand(0);
}

void utils_end()
{
	while (key_pressed() != KEY_ESC);
	SDL_Quit();
}

u16 random_bit()
{
	return (u16)SDL_rand(2);
}

u16 random(u16 range)
{
	return (u16)SDL_rand(range);
}

u32 get_free_xtd()
{
	return 1024000;
}

u8* get_mem(u32 size)
{
	return (u8*)SDL_malloc(size);
}

// TIMER

void timer_init()
{}

void timer_wait(u16 t)
{
	u32 n = get_ticks() + t;
	while (get_ticks() < n);
}

u32 get_ticks()
{
	return SDL_GetTicks() / EGA_FRAME_TIME;
}

void timer_end()
{}

// KEYBOARD

volatile u8 key_state[128];
static bool* keys;

void keyboard_init()
{
	keys = SDL_GetKeyboardState(NULL);
}

void keyboard_end()
{}

// for action keys
u8 key_pressed()
{
	SDL_Event e;
	u8 key = 0;
	while (SDL_PollEvent(&e))
	{
		if (e.type == SDL_EVENT_QUIT)
		{
			SDL_Quit();
			exit(0);
		}
		else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
			if (e.key.scancode == SDL_SCANCODE_LCTRL || e.key.scancode == SDL_SCANCODE_RCTRL) {
				key = KEY_CTRL;
			}
			else if (e.key.key == SDLK_ESCAPE) {
				key = KEY_ESC;
			}
			else if (e.key.key == SDLK_F10) {
				key = KEY_F10;
			}
			else if (e.key.key == SDLK_UP) {
				key = KEY_UP;
			}
			else if (e.key.key == SDLK_DOWN) {
				key = KEY_DOWN;
			}
			else if (e.key.key == SDLK_LEFT) {
				key = KEY_LEFT;
			}
			else if (e.key.key == SDLK_RIGHT) {
				key = KEY_RIGHT;
			}
			else if (e.key.key == SDLK_SPACE) {
				key = KEY_SPACE;
			}
		}
	}
	key_state[KEY_UP] = keys[SDL_SCANCODE_UP];
	key_state[KEY_DOWN] = keys[SDL_SCANCODE_DOWN];
	key_state[KEY_LEFT] = keys[SDL_SCANCODE_LEFT];
	key_state[KEY_RIGHT] = keys[SDL_SCANCODE_RIGHT];
	return key;
}

void any_key()
{}

