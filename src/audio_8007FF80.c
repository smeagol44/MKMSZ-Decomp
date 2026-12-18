#include "sequence.h"

void func_8007FF80(SequenceTrack *track, SequenceSlot *slot)
{
    if (!track->bit4) {
        track->bit6 = 1;
        track->bit4 = 1;
        if (!--slot->running) slot->status = 0;
    }
}
