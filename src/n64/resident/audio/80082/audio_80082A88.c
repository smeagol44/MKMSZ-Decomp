#include "track_params.h"

void wess_apply_level_command(SequenceTrack *track, int value)
{
    track->command[0] = WESS_LEVEL;
    track->command[1] = value;
    field_800A7FD0[track->driver]->setLevel(track);
}
