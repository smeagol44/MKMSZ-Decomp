#include "track_params.h"

void func_80082A24(SequenceTrack *track, int value)
{
    track->command[0] = 9;
    track->command[1] = value & 0xFF;
    track->command[2] = value >> 8;
    field_800A7FD0[track->driver]->command9(track);
}
