#include "audio_slot_command.h"

void func_800850CC(SequenceTrack *track)
{
    static unsigned char *value;

    value = (field_800A818C + track->slotIndex)->data14 +
            ((SlotCommand *)track->command)->index;
    *value = ((SlotCommand *)track->command)->value;
}
