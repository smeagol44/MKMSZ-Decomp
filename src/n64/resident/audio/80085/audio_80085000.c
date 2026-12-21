#include "audio_events.h"

extern int field_800A8020;

void wess_reset_counters(SequenceTrack *track)
{
    static unsigned char count, *value;
    unsigned char idx = track->command[1];

    if (idx == 0xFF) {
        count = ((unsigned char *)&field_800A8020)[3];
        value = (track->slotIndex + field_800A818C)->counters;
        while (count--)
            *value++ = 0xFF;
    } else {
        value = (track->slotIndex + field_800A818C)->counters + idx;
        *value = 0xFF;
    }
}
