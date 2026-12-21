#include "audio_voice.h"

void wess_retire_voice(SequenceVoice *voice)
{
    static SequenceTrack *track;

    synth_stop_voice(field_800A8210, &field_800BA460[voice->index]);
    synth_release_voice(field_800A8210, &field_800BA460[voice->index]);
    track = &field_800BCA78[voice->trackIndex];
    field_800BCA70->activeVoices--;
    track->voiceCount--;
    if (!track->voiceCount && track->stopped && !track->deferCleanup) {
        wess_stop_track(track);
    }
    voice->active = 0;
    voice->releasing = 0;
    voice->attacking = 0;
}
