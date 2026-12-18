#include "audio_synth.h"

void func_80089354(Synth *synth, VoiceUnit *unit)
{
    func_80088D7C(unit);
    func_80088D5C(unit, &synth->pending);
}
