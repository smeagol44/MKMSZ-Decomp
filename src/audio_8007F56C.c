extern void wess_queue_global_stop(int, int);
extern void wess_apply_global_stop(int, int);
#include "audio_read.h"

void wess_stop_all_with_ramp(int releaseMs)
{
    wess_queue_global_stop(1, releaseMs);
}

void wess_receive_global_stop(void)
{
    wess_apply_global_stop(0, 0);
}

void wess_receive_global_ramp(void)
{
    int releaseMs;

    wess_read_payload(&releaseMs, 4);
    wess_apply_global_stop(1, releaseMs);
}
