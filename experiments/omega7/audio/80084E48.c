#include "audio_events.h"

void func_80084E48(SequenceTrack *track)
{
    static short label;
    static unsigned target;
    static unsigned char *value;

    value = track->command[1] + (track->slotIndex + field_800A818C)->data14;
    if (*value) {
        if (*value == 0xFF)
            *value = track->command[2];
        else
            --*value;
        label = EVENT_SHORT(track->command, 3);
        if (label >= 0 && label < track->field18) {
            target = track->field38[label];
            target += (unsigned)track->field30;
            track->command = (unsigned char *)target;
            track->delta = 0;
            track->bit1 = 1;
        }
    }
}
