#include "audio_events.h"
extern unsigned char field_800BC9C4;

void wess_store_patch_byte(SequenceTrack *track)
{
    unsigned char n = EVENT_SHORT(track->command, 1);
    track->patch = n;
    field_800BC9C4 = n;
}
