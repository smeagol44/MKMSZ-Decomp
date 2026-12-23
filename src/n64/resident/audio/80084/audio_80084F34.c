#include "audio_events.h"

extern int field_800A801C;

void wess_reset_gates(SequenceTrack *track)
{
    static unsigned char count, *value;
    unsigned char idx = track->command[1];

    if (idx == 0xFF) {
        count = ((unsigned char *)&field_800A801C)[3];
        value = (track->slotIndex + wess_slots)->gates;
        while (count--)
            *value++ = 0xFF;
    } else {
        value = (track->slotIndex + wess_slots)->gates + idx;
        *value = 0xFF;
    }
}
