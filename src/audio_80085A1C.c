#include "audio_events.h"

void wess_track_call(SequenceTrack *track)
{
    unsigned target;
    short label = EVENT_SHORT(track->command, 1);
    if (label >= 0 && label < track->labelCount) {
        /* The single-track call also uses the sequence-call width. */
        *track->stackTop = (unsigned)(field_800A80A0[WESS_CALL_SEQUENCE] + track->command);
        track->stackTop++;
        target = track->labels[label];
        target += (unsigned)track->stream;
        track->command = (unsigned char *)target;
        track->delta = 0;
        track->skipAdvance = 1;
    }
}
