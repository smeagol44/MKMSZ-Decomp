#include "audio_events.h"
extern short field_800BC9C6;

void wess_store_pitch_bend(SequenceTrack *track)
{
    short n = EVENT_SHORT(track->command, 1);
    track->pitchBend = n;
    field_800BC9C6 = n;
}
