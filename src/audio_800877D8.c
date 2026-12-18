#include "audio_voice.h"

void func_800877D8(SequenceVoice *voice, int delay)
{
    func_80089B10(field_800A8210, &field_800BA460[voice->index], 0);
    func_800899C0(field_800A8210, &field_800BA460[voice->index], 0, delay * 1000);
    voice->releasing = 1;
    voice->bit5 = 0;
    voice->time = *field_800BCA88 + delay;
}
