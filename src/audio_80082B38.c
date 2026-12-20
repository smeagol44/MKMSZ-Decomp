#include "track_params.h"

extern unsigned char field_800BA560[];

void wess_with_track_command(SequenceTrack *track, int value, TrackChange apply)
{
    unsigned char *saved = track->command;
    track->command = field_800BA560;
    apply(track, value);
    track->command = saved;
}
