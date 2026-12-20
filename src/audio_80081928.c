#include "track_params.h"
#include "audio_message.h"

void wess_release_handle(int handle)
{
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (wess_bank_loaded()) {
        wess_enter_critical();
        slot = wess_find_reserved_slot(handle);
        if (slot) {
            tracks = slot->trackCount;
            remaining = sequence_state->indexCount;
            index = slot->indices;
            while (remaining--) {
                if (*index != WESS_NO_TRACK) {
                    track = sequence_state->tracks + *index;
                    track->reserved = 0;
                    field_800A7FD0[track->driver]->stopTrack(track);
                    if (!--tracks) break;
                }
                index++;
            }
            slot->reserved = 0;
        }
        wess_leave_critical();
    }
}
