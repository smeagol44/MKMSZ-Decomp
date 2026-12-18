#include "audio_voice.h"

void func_80087614(SequenceVoice *voice, SequenceTrack *track, VoiceSubpatch *subpatch,
                   VoiceWave *wave, unsigned char key, unsigned char velocity)
{
    voice->active = 1;
    voice->releasing = 0;
    voice->bit5 = 1;
    voice->trackIndex = track->index;
    voice->priority = subpatch->priority;
    voice->key = key;
    voice->velocity = velocity;
    voice->field7 = 0;
    voice->subpatch = subpatch;
    voice->wave = wave;
    voice->time = *field_800BCA88;
    track->field11++;
    field_800BCA70->activeVoices++;
    func_80086344(voice);
}
