#include "audio_slot_command.h"

void wess_write_counter(SequenceTrack *track)
{
    static unsigned char *value;

    value = (wess_slots + track->slotIndex)->counters +
            ((SlotCommand *)track->command)->index;
    *value = ((SlotCommand *)track->command)->value;
}
