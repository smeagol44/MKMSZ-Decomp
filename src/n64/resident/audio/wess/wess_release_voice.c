#include "audio_voice.h"

void wess_release_voice(SequenceVoice *voice)
{
    alSynSetPriority(alGlobals, &wess_synth_voices[voice->index], 0);
    alSynSetVol(alGlobals, &wess_synth_voices[voice->index], 0, voice->subpatch->releaseMs * 1000);
    voice->releasing = 1;
    voice->attacking = 0;
    voice->time = *field_800BCA88 + voice->subpatch->releaseMs;
}
