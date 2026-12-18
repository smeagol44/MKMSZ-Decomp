#include "audio_events.h"

void func_80085AA4(SequenceTrack *track)
{
    unsigned target;
    short label = EVENT_SHORT(track->command, 1);
    if (label >= 0 && label < track->field18) {
        target = track->field38[label];
        target += (unsigned)track->field30;
        track->command = (unsigned char *)target;
        track->delta = 0;
        track->bit1 = 1;
    }
}
