#include "audio_stream.h"

void wess_append_opcode(int opcode)
{
    if (audio_queue_full) return;
    if (audio_queue_count < AUDIO_QUEUE_CAPACITY)
        audio_queue[audio_queue_count++] = opcode;
    else
        audio_queue_full = 1;
}
