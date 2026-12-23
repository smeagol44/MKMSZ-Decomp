#include "track_params.h"

void wess_apply_level_command(SequenceTrack *track, int value)
{
    track->command[0] = WESS_LEVEL;
    track->command[1] = value;
    wess_drivers[track->driver]->setLevel(track);
}
