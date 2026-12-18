#include "audio_events.h"

void func_800859B8(SequenceTrack *track)
{
    track->rate = EVENT_SHORT(track->command, 1);
    track->step = func_80083CC4(func_80083CBC(), track->factor, track->rate);
}
