#include "audio_events.h"
extern unsigned char field_800BC9C4;

void func_80084B80(SequenceTrack *track)
{
    unsigned char n = EVENT_SHORT(track->command, 1);
    track->field4 = n;
    field_800BC9C4 = n;
}
