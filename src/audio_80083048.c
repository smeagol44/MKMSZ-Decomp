#include "track_params.h"
#include "audio_message.h"
extern unsigned char field_800BA560[];

void wess_apply_note_on(int handle, int index, unsigned char key, unsigned char velocity)
{
    SequenceTrack *track;
    unsigned char *saved;

    if (wess_bank_loaded()) {
        wess_enter_critical();
        track = wess_find_reserved_track(handle, index);
        if (track) {
            saved = track->command;
            track->command = field_800BA560;
            track->command[0] = WESS_NOTE_ON;
            track->command[1] = key;
            track->command[2] = velocity;
            field_800A7FD0[track->driver]->noteOn(track);
            track->command = saved;
        }
        wess_leave_critical();
    }
}
