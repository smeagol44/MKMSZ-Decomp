#include "audio_events.h"

void func_800850CC(SequenceTrack *track)
{
    static unsigned char *value;

    value = track->command[1] + (track->slotIndex + field_800A818C)->data14;
    *value = track->command[2];
}
