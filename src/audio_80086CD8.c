#include "audio_voice.h"

void wess_change_patch(SequenceTrack *track)
{
    static short value;

    value = (track->command[2] << 8) | track->command[1];
    track->patch = value;
}
