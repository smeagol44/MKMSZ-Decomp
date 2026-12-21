#include "sequence.h"

void wess_resume_track(SequenceTrack *track, SequenceSlot *slot)
{
    if (track->stopped) {
        track->deferCleanup = 0;
        track->stopped = 0;
        if (++slot->running) slot->status = 1;
    }
}
