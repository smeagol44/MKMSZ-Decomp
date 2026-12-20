#include "audio_events.h"

void wess_track_jump(SequenceTrack *track)
{
    unsigned target;
    short label = EVENT_SHORT(track->command, 1);
    if (label >= 0 && label < track->labelCount) {
        target = track->labels[label];
        target += (unsigned)track->stream;
        track->command = (unsigned char *)target;
        track->delta = 0;
        track->skipAdvance = 1;
    }
}
