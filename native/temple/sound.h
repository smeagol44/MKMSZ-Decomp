#ifndef AURORA_SOUND_H
#define AURORA_SOUND_H
#include "stage.h"
#include "wess.h"

typedef enum {
    SOUND_PLAY,
    SOUND_STOP,
    SOUND_ALL,
    SOUND_TAG,
    SOUND_UPDATE,
    SOUND_MUSIC_GAIN,
    SOUND_EFFECT_GAIN
} SoundKind;
typedef struct {
    SoundKind kind;
    unsigned step;
    int event, tag;
    WessTrackParams params;
} Sound;
typedef void (*SoundSink)(void *context, const Sound *sound);
void stage_listen(Stage *s, SoundSink sink, void *context);
#endif
