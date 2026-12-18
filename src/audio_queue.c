#include "audio_stream.h"

void func_800845D0(int value)
{
    if (audio_queue_full) return;
    if (audio_queue_count < 512)
        audio_queue[audio_queue_count++] = value;
    else
        audio_queue_full = 1;
}
