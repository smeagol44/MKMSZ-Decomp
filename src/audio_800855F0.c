#include "audio_events.h"

void func_800855F0(SequenceTrack *track)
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
            current->cursor--;
            current->command = (unsigned char *)*current->cursor;
            current->delta = 0;
            current->bit1 = 1;
            if (!--left) break;
        }
        index++;
    }
}
