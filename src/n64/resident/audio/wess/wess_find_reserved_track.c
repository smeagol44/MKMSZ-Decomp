#include "track_params.h"

SequenceTrack *wess_find_reserved_track(int handle, int index)
{
    if (handle > 0 && (unsigned)handle <= (unsigned)wess_slot_count) {
        SequenceSlot *slot = sequence_state->slots + (unsigned char)(handle - 1);
        if (slot->reserved) {
            int n = slot->indices[index];
            if (n != WESS_NO_TRACK) {
                SequenceTrack *track = n + sequence_state->tracks;
                if (track->reserved) return track;
            }
        }
    }
    return 0;
}
