#include "audio_events.h"

void wess_end_track(SequenceTrack *track)
{
    if (!track->reserved) {
        if (track->loop && track->position >= 16) {
            track->skipAdvance = 1;
            track->command = track->stream;
            track->command = wess_decode_delta(track->command, &track->delta);
        } else {
            wess_drivers[track->driver]->stopTrack(track);
        }
    } else {
        if (track->loop && track->position >= 16) {
            track->skipAdvance = 1;
            track->command = track->stream;
            track->command = wess_decode_delta(track->command, &track->delta);
        } else {
            wess_drivers[track->driver]->stopTrack(track);
            track->skipAdvance = 1;
        }
    }
}
