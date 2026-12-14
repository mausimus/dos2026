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
#include "IO.H"
#include "TIMER.H"
#include "UTILS.H"
#include "KEYBOARD.H"

#include <SDL3/SDL.h>

#define WINDOW_SCALE 2
#define ASPECT_RATIO 1.371428571
#define PLANE_SIZE 32768
#define EGA_PITCH (WIDTH / 8)
#define IS_EGA_MEM(addr) ((addr) >= ega_start && (addr) < ega_end)
#define WRITE_0 (write_mask & 1)
#define WRITE_1 (write_mask & 2)
#define WRITE_2 (write_mask & 4)
#define EGA_FRAME_TIME (1000 / 70)

// store planes linearly and use based on registers set
typedef u8 ega_plane[PLANE_SIZE];
typedef struct {
	ega_plane planes[4];
} ega_page;
static ega_page ega_mem[2];
static u32 ega_start = (u32)(&ega_mem[0]);
static u32 ega_end = (u32)(&ega_mem + 2);

extern u8* pages[2] = { &ega_mem[0], &ega_mem[1] };

static const SDL_Color vga_colors[] = {
	{ 0x18, 0x09, 0x09 },
	{ 0x6d, 0x39, 0x3d },
	{ 0x35, 0x3d, 0x3d },
	{ 0x98, 0x94, 0x87 },
	{ 0, 0, 0 },
	{ 0xcd, 0xc3, 0xba }
};

static const SDL_Color ega_colors[] = {
	{ 0x0, 0x0, 0x0 },
	{ 0xaa, 0x55, 0x00 },
	{ 0x55, 0x55, 0x55 },
	{ 0xaa, 0xaa, 0xaa },
	{ 0, 0, 0 },
	{ 0xff, 0xff, 0xff }
};

static SDL_Window* window;
static SDL_Surface* screen;
static SDL_Surface* surface;

static u8 write_mask;
static u8 read_plane;
static u8 display_page;

static Uint64 prev_ticks = 0;
static Uint64 running_ticks = 0;
static Uint64 last_frame = 0;

// EGAVGA

void ega_gfx(bool ega)
{
	window = SDL_CreateWindow("By a Whisker!", WIDTH * WINDOW_SCALE, HEIGHT * WINDOW_SCALE * ASPECT_RATIO, 0);
	if (!window)
		abort();

	screen = SDL_GetWindowSurface(window);
	if (!screen)
		abort();

	SDL_Palette* palette = SDL_CreatePalette(6);
	if (!SDL_SetPaletteColors(palette, ega ? ega_colors : vga_colors, 0, 6))
		abort();
	surface = SDL_CreateSurface(WIDTH, HEIGHT, SDL_PIXELFORMAT_INDEX8);
	if (!SDL_SetSurfacePalette(surface, palette))
		abort();
}

static void render_page(u8 p)
{
	// convert bitplanes to linear indexed
	u8* pixels = (u8*)surface->pixels;
	for (int y = 0; y < HEIGHT; y++)
		for (int x = 0; x < WIDTH; x++)
		{
			u8 color = 0;
			for (int l = 0; l < 3; l++)
			{
				int pix_ofs = (x / 8) + (WIDTH / 8) * y;
				int bit_ofs = 7 - (x % 8);
				if (ega_mem[p].planes[l][pix_ofs] & (1 << bit_ofs))
					color |= (1 << l);
			}
			pixels[x + surface->pitch * y] = color;
		}
}

void ega_text()
{
	SDL_Renderer* renderer = SDL_CreateSoftwareRenderer(screen);
	SDL_SetRenderScale(renderer, WINDOW_SCALE, WINDOW_SCALE * 2);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);

	// render end plaque
	u8 text_mem[END_SIZE];
	char str[2] = { 0, 0 };
	io_load("END.BIN", text_mem, END_SIZE);
	u8* ch = text_mem;
	u8* at = text_mem + 1;
	for (int y = 0; y < 12; y++)
	{
		for (int x = 0; x < 80; x++, ch += 2, at += 2)
		{
			if ((*at >> 4) != 0)
			{
				// attribute - background color
				u8 r = 0, g = 0, b = 0;
				if (*at & 16)
					b = 170;
				if (*at & 32)
					g = 170;
				if (*at & 64)
					r = 170;
				SDL_SetRenderDrawColor(renderer, r, g, b, 255);
				SDL_FRect rect = { .x = x * 8, .y = y * 8, .w = 8, .h = 8 };
				SDL_RenderFillRect(renderer, &rect);
			}
			if (*ch != ' ')
			{
				// attribute - foreground color
				u8 r = 0, g = 0, b = 0;
				if (*at & 1)
					b = 170;
				if (*at & 2)
					g = 170;
				if (*at & 4)
					r = 170;
				if (*at & 8)
				{
					r += 85; g += 85; b += 85;
				}
				SDL_SetRenderDrawColor(renderer, r, g, b, 255);
				str[0] = *ch;
				SDL_RenderDebugText(renderer, x * 8, y * 8, str);
			}
		}
	}

	SDL_RenderPresent(renderer);
	SDL_UpdateWindowSurface(window);
	SDL_DestroyRenderer(renderer);
	SDL_DestroySurface(surface);
}

void ega_vsync()
{
	render_page(display_page);
	SDL_BlitSurfaceScaled(surface, NULL, screen, NULL, SDL_SCALEMODE_PIXELART);
	if (!SDL_UpdateWindowSurface(window))
		abort();

	while (SDL_GetTicks() / EGA_FRAME_TIME <= last_frame); // wait until frame increases
	last_frame = SDL_GetTicks() / EGA_FRAME_TIME;

	Uint64 now_ticks = SDL_GetTicks();
	Uint64 frame_time = now_ticks - prev_ticks;
	if (game.state == Running)
	{
		running_ticks += frame_time;
		while (running_ticks > EGA_FRAME_TIME)
		{
			game.target++;
			running_ticks -= SDL_min(EGA_FRAME_TIME, running_ticks);
		}
	}
	prev_ticks = now_ticks;
}

void ega_flip(u8 p)
{
	display_page = p;
	ega_vsync();
}

void ega_clear(u8 p, u8 c)
{
	if (WRITE_0)
		memset(ega_mem[p].planes[0], c ? 0xFF : 0, HEIGHT * WIDTH / 8);
	if (WRITE_1)
		memset(ega_mem[p].planes[1], c ? 0xFF : 0, HEIGHT * WIDTH / 8);
	if (WRITE_2)
		memset(ega_mem[p].planes[2], c ? 0xFF : 0, HEIGHT * WIDTH / 8);
}

void ega_image_box(u8 p, u16 x, u16 y, u16 w, u16 h, u8* image)
{
	u8* src = image + ega_ofs(x, y);
	u8* dest = (u8*)ega_addr(p, x, y);
	ega_copy((u32)src, (u32)dest, w, h);
}

void ega_write_mask(u8 mask)
{
	write_mask = mask;
}

void ega_read_plane(u8 plane)
{
	read_plane = plane;
}

u32 ega_addr(u8 p, u16 x, u16 y)
{
	return (u32)ega_mem[p].planes + ega_ofs(x, y);
}

u32 ega_ofs(u16 x, u16 y)
{
	return (x / 8) + EGA_PITCH * y;
}

void ega_fill_plane(u32 dest, u16 w, u16 h, u8 v)
{
	u8* d = (u8*)dest;
	for (int y = 0; y < h; y++)
	{
		memset(d, v, w / 8);
		d += EGA_PITCH;
	}
}

void ega_fill(u32 dest, u16 w, u16 h, u8 v)
{
	if (IS_EGA_MEM(dest))
	{
		if (WRITE_0)
			ega_fill_plane(dest, w, h, v);
		if (WRITE_1)
			ega_fill_plane(dest + PLANE_SIZE, w, h, v);
		if (WRITE_2)
			ega_fill_plane(dest + 2 * PLANE_SIZE, w, h, v);
	}
	else
	{
		ega_fill_plane(dest, w, h, v);
	}
}

void ega_sprite(u32 dest, u8 w, u8 h, u8* data)
{
	ega_sprite_clip(dest, w, h, data, 0);
}

void ega_sprite_clip(u32 dest, u8 w, u8 h, u8* data, u8 skip)
{
	if (IS_EGA_MEM(dest))
	{
		if (WRITE_1)
			dest += PLANE_SIZE;
		else if (WRITE_2)
			dest += PLANE_SIZE * 2;
	}
	u8* d = (u8*)dest;
	for (int y = 0; y < h; y++)
	{
		for (int x = 0; x < w / 8; x++)
		{
			u8 sd = *data++;
			u8 sm = *data++;
			u8 scr = *d;
			*d++ = (scr & sm) | sd;
		}
		data += skip;
		d += EGA_PITCH - (w / 8);
	}
}

void ega_char(u32 dest, u8 shift, char c, u8* font)
{
	if (WRITE_1)
		dest += PLANE_SIZE;
	else if (WRITE_2)
		dest += PLANE_SIZE * 2;

	// left side
	font += c * 24;
	u8* d = (u8*)dest;
	for (int y = 0; y < 12; y++)
	{
		u8 s = *d;
		u8 cd = (*(font + y)) >> shift;
		*d |= cd;
		d += EGA_PITCH;
	}
	if (shift != 0)
	{
		// right side
		d = (u8*)dest + 1;
		shift = 8 - shift;
		for (int y = 0; y < 12; y++)
		{
			u8 s = *d;
			u8 cd = (*(font + y)) << shift;
			*d |= cd;
			d += EGA_PITCH;
		}
	}
}

void ega_string(u32 dest, u8 shift, const char* c, u8* font)
{
	u32 start = dest;
	u8 sshift = shift;
	for (;;)
	{
		u8 ch = *c++;
		switch (ch)
		{
		case 0:
			return;
		case '\n':
			start += EGA_PITCH * 12;
			dest = start;
			shift = sshift;
			break;
		default:
		{
			u8 w = font[256 * 24 + ch];
			ega_char(dest, shift, ch, font);
			if (w >= 9)
			{
				ega_char(dest + 1, shift, ch, font + 12);
			}
			shift += w;
			while (shift > 7)
			{
				dest++;
				shift -= 8;
			}
		}
		break;
		}
	}
}

// string size (unrounded)
void ega_string_wh(const char* c, u8* font, u16* w, u16* h)
{
	*w = 0;
	*h = 12;
	for (;;)
	{
		u8 ch = *c++;
		if (ch == 0)
			return;
		*w += font[256 * 24 + ch];
	}
}

// string size (w rounded up to 8)
void ega_string_wh8(const char* c, u8* font, u16* w, u16* h)
{
	ega_string_wh(c, font, w, h);
	*w = (*w + 7) * 0xFFF8;
}

// image (640) to image (640)
void ega_copy_plane(u32 src, u32 dest, u16 w, u16 h)
{
	u8* s = (u8*)src;
	u8* d = (u8*)dest;
	for (int y = 0; y < h; y++)
	{
		memcpy(d, s, w / 8);
		s += EGA_PITCH;
		d += EGA_PITCH;
	}
}

void ega_copy(u32 src, u32 dest, u16 w, u16 h)
{
	// we are reading specific plane
	if (IS_EGA_MEM(src))
		src += read_plane * PLANE_SIZE;

	// we are writing to specific plane(s)
	if (IS_EGA_MEM(dest))
	{
		if (WRITE_0)
			ega_copy_plane(src, dest, w, h);
		if (WRITE_1)
			ega_copy_plane(src, dest + PLANE_SIZE, w, h);
		if (WRITE_2)
			ega_copy_plane(src, dest + 2 * PLANE_SIZE, w, h);
	}
	else
	{
		ega_copy_plane(src, dest, w, h);
	}
}

// image (640) to linear (0)
void ega_read(u32 dest, u32 buf, u16 w, u16 h)
{
	u8* d = (u8*)dest;
	u8* b = (u8*)buf;
	for (int y = 0; y < h; y++)
	{
		memcpy(b, d, w / 8);
		d += EGA_PITCH;
		b += w / 8;
	}
}

// linear (0) to image (640)
void ega_write(u32 dest, u32 buf, u16 w, u16 h)
{
	u8* d = (u8*)dest;
	u8* b = (u8*)buf;
	for (int y = 0; y < h; y++)
	{
		memcpy(d, b, w / 8);
		d += EGA_PITCH;
		b += w / 8;
	}
}

// shift interleaved sprite data (image & mask) by number of bits
void ega_shift(u8* src, u8* dest, u8 shift, u16 count)
{
	const u8 keep_bits = (u8)(0xFF >> shift);  // 00111111
	const u8 left_bits = ~keep_bits;           // 11000000
	const u32 sc1 = (count - 1) << 1;
	// padding using last source byte
	dest[0] = src[sc1];
	dest[sc1] = src[sc1];
	while (count-- > 1) {
		u8 src_data = *src;
		u8* dst_data = dest;
		u8* dst_data_2 = dest + 2;

		// left bits
		u8 left_data = src_data >> shift;
		*dst_data = (*dst_data & left_bits) | left_data;

		// right bits
		u8 right_data = src_data << (8 - shift);
		*dst_data_2 = (*dst_data_2 & keep_bits) | right_data;

		src += 2;
		dest += 2;
	}
}

void ega_shift2(u8* src, u8* dest, u8 shift, u16 count)
{
	ega_shift(src, dest, shift, count);
	ega_shift(src + 1, dest + 1, shift, count);
}
