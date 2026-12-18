#include "audio_events.h"

void func_80085B10(SequenceTrack *track)
{
    track->cursor--;
    track->command = (unsigned char *)*track->cursor;
    track->command = func_80084860(track->command, &track->delta);
    track->delta = 0;
    track->bit1 = 1;
}
