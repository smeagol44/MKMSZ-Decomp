#include "audio_stream.h"

void wess_drain_queue(void)
{
    int i;

    audio_queue_full = 0;
    audio_read = audio_payload;
    /* The count is live while the handlers run. Lock only for the reset. */
    for (i = 0; i < audio_queue_count; i++) {
        audio_commands[audio_queue[i]]();
    }
    wess_enter_critical();
    audio_queue_count = 0;
    audio_write = audio_payload;
    wess_leave_critical();
}
