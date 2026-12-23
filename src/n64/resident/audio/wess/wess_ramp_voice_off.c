#include "audio_voice.h"

void wess_ramp_voice_off(SequenceVoice *voice, int releaseMs)
{
    alSynSetPriority(alGlobals, &wess_synth_voices[voice->index], 0);
    alSynSetVol(alGlobals, &wess_synth_voices[voice->index], 0, releaseMs * 1000);
    voice->releasing = 1;
    voice->attacking = 0;
    voice->time = *field_800BCA88 + releaseMs;
}
