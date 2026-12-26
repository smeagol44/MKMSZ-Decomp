#ifndef AZ_SOUND_H
#define AZ_SOUND_H
#include "stage.h"
#include <byward/mixer.h>

/* This image's bank, and the sound descriptors that gameplay uses. */
enum { WESS_SFX_COUNT = 564 };
extern const WessLayout mkmsz_sounds;
WessLayout stage_sounds(const Stage *stage);
enum { MUSIC_TAG = 1 };

/* Receive the game's sound requests by value from the next step on. */
void stage_listen(Stage *s, SoundSink sink, void *context);
#endif
