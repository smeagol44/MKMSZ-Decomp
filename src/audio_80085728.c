#include "audio_events.h"

void func_80085728(SequenceTrack *track)
{
    static SequenceSlot *slot;
    static SequenceTrack *current;
    static unsigned char *index;
    static int left, count;

    if (!track->bit5) {
        slot = field_800A8190->slots + track->slotIndex;
        count = field_800A8190->indexCount;
        left = slot->trackCount;
        index = slot->indices;
        while (count--) {
            if (*index != 0xFF) {
                current = *index + field_800A8188;
                field_800A7FD0[current->driver]->dispatch(current);
                if (!--left) break;
            }
            index++;
        }
    } else {
        slot = field_800A8190->slots + track->slotIndex;
        count = field_800A8190->indexCount;
        left = slot->trackCount;
        index = slot->indices;
        while (count--) {
            if (*index != 0xFF) {
                current = *index + field_800A8188;
                field_800A7FD0[current->driver]->dispatch(current);
                if (!--left) break;
            }
            index++;
        }
        track->bit1 = 1;
    }
}
