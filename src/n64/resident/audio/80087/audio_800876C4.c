#include "audio_voice.h"

void wess_retire_voice(SequenceVoice *voice)
{
    static SequenceTrack *track;

    alSynStopVoice(alGlobals, &wess_synth_voices[voice->index]);
    alSynFreeVoice(alGlobals, &wess_synth_voices[voice->index]);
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
