#include "audio_events.h"
extern short field_800BC9C6;

void func_80084BB0(SequenceTrack *track)
{
    short n = EVENT_SHORT(track->command, 1);
    track->field6 = n;
    field_800BC9C6 = n;
}
