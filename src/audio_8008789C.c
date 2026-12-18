#include "audio_voice.h"

void func_8008789C(SequenceVoice *voice)
{
    func_80089B10(field_800A8210, &field_800BA460[voice->index], 0);
    func_800899C0(field_800A8210, &field_800BA460[voice->index], 0, voice->subpatch->release * 1000);
    voice->releasing = 1;
    voice->bit5 = 0;
    voice->time = *field_800BCA88 + voice->subpatch->release;
}
