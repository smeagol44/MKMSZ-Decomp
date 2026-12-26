#ifndef AZ_CHIME_H
#define AZ_CHIME_H
#include "frontend.h"
#include <byward/mixer.h>

/* Menu cues from the local bank. Move and Back use the password
 * screen's undo effect. Without resources the menus are silent. */
typedef struct {
    SDL_AudioStream *stream;
    int16_t *clip[CUE_COUNT];
    size_t frames[CUE_COUNT];
} Chime;

/* false, with nothing to close, if there is no sound device. */
bool chime_open(Chime *c, const uint8_t *rom);
void chime_close(Chime *c);
void chime_play(Chime *c, Cue cue, MixerLevels levels);
#endif
