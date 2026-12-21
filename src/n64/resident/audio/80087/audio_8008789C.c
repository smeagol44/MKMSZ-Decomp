#include "audio_voice.h"

void wess_release_voice(SequenceVoice *voice)
{
    synth_set_voice_priority(field_800A8210, &field_800BA460[voice->index], 0);
    synth_ramp_voice_level(field_800A8210, &field_800BA460[voice->index], 0, voice->subpatch->releaseMs * 1000);
    voice->releasing = 1;
    voice->attacking = 0;
    voice->time = *field_800BCA88 + voice->subpatch->releaseMs;
}
