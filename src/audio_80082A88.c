#include "track_params.h"

void func_80082A88(SequenceTrack *track, int value)
{
    track->command[0] = 12;
    track->command[1] = value;
    field_800A7FD0[track->driver]->update(track);
}
