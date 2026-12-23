#include "audio_events.h"

void wess_track_return(SequenceTrack *track)
{
    track->stackTop--;
    track->command = (unsigned char *)*track->stackTop;
    /* Consume the encoded delta bytes, but resume at zero delay. */
    track->command = wess_decode_delta(track->command, &track->delta);
    track->delta = 0;
    track->skipAdvance = 1;
}
