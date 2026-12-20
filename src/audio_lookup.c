#include "audio_message.h"
#include "track_params.h"

void wess_apply_track_change(int handle, int index, int value, TrackChange apply)
{
    if (wess_bank_loaded()) {
        SequenceTrack *track;
        wess_enter_critical();
        track = wess_find_reserved_track(handle, index);
        if (track) wess_with_track_command(track, value, apply);
        wess_leave_critical();
    }
}
