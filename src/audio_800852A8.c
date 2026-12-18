#include "audio_events.h"

void func_800852A8(SequenceTrack *track)
{
    static short label, count;
    static unsigned target;
    static unsigned char left, *index;
    static SequenceTrack *current;
    static SequenceSlot *slot;

    label = EVENT_SHORT(track->command, 1);
    if (label < 0 || label >= track->field18) return;
    slot = track->slotIndex + field_800A818C;
    count = *(short *)(field_800A8190->table->entries + slot->sequence * 16);
    left = slot->trackCount;
    index = slot->indices;
    while (count--) {
        if (*index != 0xFF) {
            current = *index + field_800A8188;
            *current->cursor = (unsigned)(field_800A80A0[26] + current->command);
            current->cursor++;
            target = current->field38[label];
            target += (unsigned)current->field30;
            current->command = (unsigned char *)target;
            current->delta = 0;
            current->bit1 = 1;
            if (!--left) break;
        }
        index++;
    }
}
