#include "audio_events.h"

extern int field_800A8020;

void func_80085000(SequenceTrack *track)
{
    static unsigned char count, *value;
    unsigned char idx = track->command[1];

    if (idx == 0xFF) {
        count = ((unsigned char *)&field_800A8020)[3];
        value = (track->slotIndex + field_800A818C)->data14;
        while (count--)
            *value++ = 0xFF;
    } else {
        value = (track->slotIndex + field_800A818C)->data14 + idx;
        *value = 0xFF;
    }
}
