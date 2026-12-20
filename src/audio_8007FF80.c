#include "sequence.h"

void wess_pause_track(SequenceTrack *track, SequenceSlot *slot)
{
    if (!track->stopped) {
        track->deferCleanup = 1;
        track->stopped = 1;
        if (!--slot->running) slot->status = 0;
    }
}
