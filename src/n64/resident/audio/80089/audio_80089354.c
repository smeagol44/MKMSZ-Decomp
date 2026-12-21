#include "audio_synth.h"

void synth_defer_unit(Synth *synth, VoiceUnit *unit)
{
    audio_unlink_node(unit);
    audio_insert_after(unit, &synth->pending);
}
