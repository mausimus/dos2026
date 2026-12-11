/* By a Whisker!
* Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
* https://github.com/mausimus/dos2026
* MIT License
*/

// emulates OPL3 using Nuked OPL3 emulator and outputs via SDL

#include "COMMON.H"
#include "AUDIO.H"
#include "opl3.h"

#include <SDL3/SDL.h>

#define FREQ 44100
#define CHANNELS 2
#define SAMPLE_SIZE (CHANNELS * sizeof(int16_t))
#define SAMPLES_PER_FRAME (FREQ / 70)
#define SAMPLES_PER_TICK (FREQ / 560)
#define TICKS_PER_FRAME (560 / 70)

bool opl3;
bool init;

// Nuked chip
static opl3_chip opl_chip;

// SDL audio
static SDL_AudioStream* stream;
static SDL_AudioSpec spec = {
	.format = SDL_AUDIO_S16LE,
	.channels = CHANNELS,
	.freq = FREQ
};

// buffer to generate samples to
static int16_t* audio_buf;
static int audio_len = 4096;

void adlib_out(u8 chip, u8 reg, u8 value)
{
	// Nuked interprets 9th bit of register as slot
	OPL3_WriteReg(&opl_chip, reg + (chip << 8), value);
}

void audio_callback(void* userdata, SDL_AudioStream* stream, int additional_amount, int total_amount)
{
	// SDL asks for data amount in bytes
	int samples_requested = additional_amount / SAMPLE_SIZE;
	// provide at least requested amount
	int ticks_required = (samples_requested + SAMPLES_PER_TICK - 1) / SAMPLES_PER_TICK;
	int amount_required = ticks_required * SAMPLES_PER_TICK * SAMPLE_SIZE;
	if (audio_len < amount_required)
	{
		// resize buffer if needed
		audio_buf = (int16_t*)realloc(audio_buf, amount_required);
		audio_len = amount_required;
	}
	int buf_ptr = 0;
	for (int t = 0; t < ticks_required; t++)
	{
		audio_tick();
		OPL3_GenerateStream(&opl_chip, audio_buf + buf_ptr, SAMPLES_PER_TICK);
		buf_ptr += SAMPLES_PER_TICK * SAMPLE_SIZE / sizeof(int16_t);
	}
	SDL_PutAudioStreamData(stream, audio_buf, amount_required);
}

void adlib_init(u8 chip)
{
	if (chip == 0)
	{
		if (!init)
		{
			audio_buf = (int16_t*)malloc(audio_len);
			stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &audio_callback, NULL);
			SDL_ResumeAudioStreamDevice(stream);
			OPL3_Reset(&opl_chip, FREQ);
			init = true;
		}
		else
		{
			SDL_PauseAudioStreamDevice(stream);
			init = false;
		}
	}
}

bool adlib_opl3()
{
	return true;
}
