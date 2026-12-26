#include "chime.h"
#include "cartridge.h"
#include "sound.h"
#include <SDL3/SDL.h>
#include <stdlib.h>

/* The password screen's undo (0x1000 in confirmation) uses the cursor
 * effect. Other screens share 0x1fd for exit and accept. Use the former
 * convention consistently, including confirmations in the pause menu. */
static const int effects[CUE_COUNT] = {[CUE_MOVE] = 0x1fc, [CUE_PICK] = 0x1fd, [CUE_BACK] = 0x1fc};

bool chime_open(Chime *c, const uint8_t *rom)
{
    WessBank bank;
    char error[128];
    const SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, WESS_OUTPUT_RATE};
    *c = (Chime){0};
    if (!wess_bank_load(&bank, rom, ROM_SIZE, &mkmsz_sounds, error, sizeof error)) return SDL_SetError("%s", error);
    for (int i = CUE_MOVE; i < CUE_COUNT; ++i) c->clip[i] = wess_clip(&bank, effects[i], &c->frames[i]);
    wess_bank_free(&bank);
    if (c->clip[CUE_MOVE] && c->clip[CUE_PICK] && c->clip[CUE_BACK] && SDL_InitSubSystem(SDL_INIT_AUDIO) &&
        (c->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL)) != NULL &&
        SDL_ResumeAudioStreamDevice(c->stream))
        return true;
    chime_close(c);
    return false;
}

void chime_close(Chime *c)
{
    if (c->stream) SDL_DestroyAudioStream(c->stream);
    for (int i = 0; i < CUE_COUNT; ++i) free(c->clip[i]);
    *c = (Chime){0};
}

/* The newest one cuts off the one before, as fast steps through a list do in
 * the game. Levels are squared, as the mixer has them. */
void chime_play(Chime *c, Cue cue, MixerLevels levels)
{
    if (!c->stream || !c->clip[cue]) return;
    const float level = (float)(levels.master * levels.effects) / 10000;
    SDL_ClearAudioStream(c->stream);
    SDL_SetAudioStreamGain(c->stream, level * level);
    SDL_PutAudioStreamData(c->stream, c->clip[cue], (int)(c->frames[cue] * 4));
}
