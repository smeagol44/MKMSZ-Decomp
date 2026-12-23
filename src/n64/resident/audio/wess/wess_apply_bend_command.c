#include "track_params.h"

void wess_apply_bend_command(SequenceTrack *track, int value)
{
    track->command[0] = WESS_PITCH_BEND;
    track->command[1] = value & 0xFF;
    track->command[2] = value >> 8;
    wess_drivers[track->driver]->setPitchBend(track);
}
