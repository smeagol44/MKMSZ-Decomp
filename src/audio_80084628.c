#include "audio_stream.h"

void func_80084628(void *source, int bytes)
{
    if (!audio_queue_full) {
        if (audio_payload - audio_write + 0x2000 >= bytes) {
            func_800845A0(audio_write, source, bytes);
            audio_write += bytes;
        } else {
            if (audio_queue_count > 0) audio_queue_count--;
            audio_queue_full = 1;
        }
    }
}
