#include "audio_slot_command.h"

void func_80084E48(SequenceTrack *track)
{
    static short label;
    static unsigned target;
    static unsigned char *value;

    value = (field_800A818C + track->slotIndex)->data14 +
            ((SlotCommand *)track->command)->index;
    if (*value) {
        if (*value == 0xFF)
            *value = ((SlotCommand *)track->command)->value;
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
