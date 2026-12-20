#include "track_params.h"

void wess_apply_pan_command(SequenceTrack *track, int value)
{
    track->command[0] = WESS_PAN;
    track->command[1] = value;
    field_800A7FD0[track->driver]->setPan(track);
}
