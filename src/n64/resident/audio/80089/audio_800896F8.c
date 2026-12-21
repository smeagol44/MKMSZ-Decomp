#include "audio_synth.h"

int synth_select_unit(Synth *synth, VoiceUnit **selected, short priority)
{
    VoiceUnit *unit;
    int replace = 0;

    unit = (VoiceUnit *)synth->pending.next;
    if (!unit)
        unit = (VoiceUnit *)synth->available.next;
    if (unit) {
        *selected = unit;
        audio_unlink_node(unit);
        audio_insert_after(unit, &synth->active);
    } else {
        for (unit = (VoiceUnit *)synth->active.next; unit; unit = (VoiceUnit *)unit->link.next) {
            if (unit->voice->priority <= priority && !unit->delay) {
                *selected = unit;
                replace = 1;
                priority = unit->voice->priority;
            }
        }
    }
    return replace;
}
