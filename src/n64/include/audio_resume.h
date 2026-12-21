#ifndef AUDIO_RESUME_H
#define AUDIO_RESUME_H

#include "sequence.h"

typedef struct {
    short sequence, index;
    unsigned char key, velocity, pad[2];
    VoiceSubpatch *patch;
    VoiceWave *wave;
} PausedVoice;

typedef struct {
    int count;
    int mask;
    PausedVoice entries[32];
} PausedVoices;

extern PausedVoices field_800BCAF0;
extern PausedVoices *field_800A81FC;
extern void wess_select_voice(SequenceTrack *, VoiceSubpatch *, VoiceWave *, unsigned char, unsigned char);

#endif
