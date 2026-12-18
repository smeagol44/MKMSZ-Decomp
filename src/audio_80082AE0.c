#include "track_params.h"

void func_80082AE0(SequenceTrack *track, int value)
{
    track->command[0] = 13;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command13(track);
}
