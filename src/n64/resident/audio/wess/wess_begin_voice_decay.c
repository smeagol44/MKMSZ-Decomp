#include "audio_voice.h"

void wess_begin_voice_decay(SequenceVoice *voice)
{
    static unsigned volume;
    static SequenceTrack *track;

    track = &field_800BCA78[voice->trackIndex];
    if (track->kind == WESS_SFX) {
        volume = (unsigned)voice->velocity * voice->subpatch->level *
                 track->level * field_800A81EC >> 13;
    } else {
        volume = (unsigned)voice->velocity * voice->subpatch->level *
                 track->level * field_800A81F0 >> 13;
    }
    volume = voice->subpatch->decayLevel * volume >> 7;
    if (field_800A8030) {
        alSynSetVol(alGlobals, &wess_synth_voices[voice->index],
                      (short)volume, voice->subpatch->decayMs * 1000);
    }
    voice->attacking = 0;
}
