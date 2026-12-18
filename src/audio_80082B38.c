#include "track_params.h"

extern unsigned char field_800BA560[];

void func_80082B38(SequenceTrack *track, int value, TrackChange apply)
{
    unsigned char *saved = track->command;
    track->command = field_800BA560;
    apply(track, value);
    track->command = saved;
}
