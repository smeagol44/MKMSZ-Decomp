#include "audio_voice.h"

void func_80086CD8(SequenceTrack *track)
{
    static short value;

    value = (track->command[2] << 8) | track->command[1];
    track->field4 = value;
}
