#include "audio_voice.h"

void wess_bind_voice(SequenceVoice *voice, SequenceTrack *track, VoiceSubpatch *subpatch,
                   VoiceWave *wave, unsigned char key, unsigned char velocity)
{
    voice->active = 1;
    voice->releasing = 0;
    voice->attacking = 1;
    voice->trackIndex = track->index;
    voice->priority = subpatch->priority;
    voice->key = key;
    voice->velocity = velocity;
    voice->pendingRelease = 0;
    voice->subpatch = subpatch;
    voice->wave = wave;
    voice->time = *field_800BCA88;
    track->voiceCount++;
    field_800BCA70->activeVoices++;
    wess_start_voice(voice);
}
