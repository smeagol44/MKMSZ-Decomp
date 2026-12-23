#include "track_params.h"
#include "audio_message.h"

void wess_play_handle_track_with_params(int handle, int index, TrackParams *params)
{
    SequenceSlot *slot;
    SequenceTrack *track;
    if (wess_bank_loaded()) {
        wess_enter_critical();
        slot = wess_find_reserved_slot(handle);
        if (slot) {
            track = wess_find_reserved_track(handle, index);
            if (track) {
                wess_resume_track(track, slot);
                wess_write_track_params(track, params);
            }
        }
        wess_leave_critical();
    }
}
