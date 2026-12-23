#include "audio_synth.h"

int _allocatePVoice(Synth *synth, VoiceUnit **selected, short priority)
{
    VoiceUnit *unit;
    int replace = 0;

    unit = (VoiceUnit *)synth->pending.next;
    if (!unit)
        unit = (VoiceUnit *)synth->available.next;
    if (unit) {
        *selected = unit;
        alUnlink(unit);
        alLink(unit, &synth->active);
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
