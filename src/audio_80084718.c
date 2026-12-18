#include "audio_stream.h"

void func_80084718(void)
{
    int i;

    audio_queue_full = 0;
    audio_read = audio_payload;
    for (i = 0; i < audio_queue_count; i++) {
        audio_commands[audio_queue[i]]();
    }
    func_80083C3C();
    audio_queue_count = 0;
    audio_write = audio_payload;
    func_80083C7C();
}
