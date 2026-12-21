#include "audio_events.h"

void wess_end_sequence(SequenceTrack *track)
{
    static SequenceSlot *slot;
    static SequenceTrack *current;
    static unsigned char *index;
    static int left, count;

    if (!track->reserved) {
        slot = field_800A8190->slots + track->slotIndex;
        count = field_800A8190->indexCount;
        left = slot->trackCount;
        index = slot->indices;
        while (count--) {
            if (*index != WESS_NO_TRACK) {
                current = *index + field_800A8188;
                field_800A7FD0[current->driver]->stopTrack(current);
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
            if (*index != WESS_NO_TRACK) {
                current = *index + field_800A8188;
                field_800A7FD0[current->driver]->stopTrack(current);
                if (!--left) break;
            }
            index++;
        }
        track->skipAdvance = 1;
    }
}
