#include "audio_slot_command.h"

void wess_counter_jump(SequenceTrack *track)
{
    static short label;
    static unsigned target;
    static unsigned char *value;

    value = (field_800A818C + track->slotIndex)->counters +
            ((SlotCommand *)track->command)->index;
    if (*value) {
        if (*value == 0xFF)
            *value = ((SlotCommand *)track->command)->value;
        else
            --*value;
        label = EVENT_SHORT(track->command, 3);
        if (label >= 0 && label < track->labelCount) {
            target = track->labels[label];
            target += (unsigned)track->stream;
            track->command = (unsigned char *)target;
            track->delta = 0;
            track->skipAdvance = 1;
        }
    }
}
