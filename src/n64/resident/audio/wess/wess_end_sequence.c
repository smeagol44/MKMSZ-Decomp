#include "audio_events.h"

void wess_end_sequence(SequenceTrack *track)
{
    static SequenceSlot *slot;
    static SequenceTrack *current;
    static unsigned char *index;
    static int left, count;

    if (!track->reserved) {
        slot = wess_driver_state->slots + track->slotIndex;
        count = wess_driver_state->indexCount;
        left = slot->trackCount;
        index = slot->indices;
        while (count--) {
            if (*index != WESS_NO_TRACK) {
                current = *index + wess_tracks;
                wess_drivers[current->driver]->stopTrack(current);
                if (!--left) break;
            }
            index++;
        }
    } else {
        slot = wess_driver_state->slots + track->slotIndex;
        count = wess_driver_state->indexCount;
        left = slot->trackCount;
        index = slot->indices;
        while (count--) {
            if (*index != WESS_NO_TRACK) {
                current = *index + wess_tracks;
                wess_drivers[current->driver]->stopTrack(current);
                if (!--left) break;
            }
            index++;
        }
        track->skipAdvance = 1;
    }
}
