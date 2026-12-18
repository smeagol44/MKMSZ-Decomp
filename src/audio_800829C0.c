#include "track_params.h"

void func_800829C0(SequenceTrack *track, int value)
{
    track->command[0] = 7;
    track->command[1] = value & 0xFF;
    track->command[2] = value >> 8;
    field_800A7FD0[track->driver]->command7(track);
}
