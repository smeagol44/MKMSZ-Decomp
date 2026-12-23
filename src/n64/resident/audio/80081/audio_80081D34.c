#include "track_params.h"
#include "audio_message.h"

void wess_set_handle_params(int handle, TrackParams *params)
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
                    /* The assembly setter retains its hardware-masked shift. */
                    wess_write_track_params(track, params);
                    if (!--tracks) break;
                }
                index++;
            }
        }
        wess_leave_critical();
    }
}
