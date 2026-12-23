#include "audio_synth.h"

void _freePVoice(Synth *synth, VoiceUnit *unit)
{
    alUnlink(unit);
    alLink(unit, &synth->pending);
}
