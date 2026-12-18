#include "sequence.h"

void func_8007FF30(SequenceTrack *track, SequenceSlot *slot)
{
    if (track->bit4) {
        track->bit6 = 0;
        track->bit4 = 0;
        if (++slot->running) slot->status = 1;
    }
}
