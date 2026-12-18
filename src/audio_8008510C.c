#include "audio_events.h"

void func_8008510C(SequenceTrack *track)
{
    static short count;
    static unsigned char left, *index;
    static SequenceTrack *current;
    static SequenceSlot *slot;

    slot = track->slotIndex + field_800A818C;
    count = *(short *)(field_800A8190->table->entries + slot->sequence * 16);
    left = slot->trackCount;
    index = slot->indices;
    while (count--) {
        if (*index != 0xFF) {
            current = *index + field_800A8188;
            current->rate = EVENT_SHORT(track->command, 1);
            current->step = func_80083CC4(func_80083CBC(),
                current->factor, current->rate);
            if (!--left) break;
        }
        index++;
    }
}
