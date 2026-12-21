#include "track_params.h"

void wess_apply_patch_command(SequenceTrack *track, int value)
{
    track->command[0] = WESS_PATCH;
    track->command[1] = value & 0xFF;
    track->command[2] = value >> 8;
    field_800A7FD0[track->driver]->setPatch(track);
}
