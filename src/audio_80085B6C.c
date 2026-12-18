#include "audio_events.h"

void func_80085B6C(SequenceTrack *track)
{
    if (!track->bit5) {
        if (track->bit2 && track->position >= 16) {
            track->bit1 = 1;
            track->command = track->field30;
            track->command = func_80084860(track->command, &track->delta);
        } else {
            field_800A7FD0[track->driver]->dispatch(track);
        }
    } else {
        if (track->bit2 && track->position >= 16) {
            track->bit1 = 1;
            track->command = track->field30;
            track->command = func_80084860(track->command, &track->delta);
        } else {
            field_800A7FD0[track->driver]->dispatch(track);
            track->bit1 = 1;
        }
    }
}
