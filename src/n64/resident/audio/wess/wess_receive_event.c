#include "audio_read.h"
extern void wess_apply_event_stop(int, int, int);

void wess_receive_event_stop(void)
{
    int id;

    wess_read_payload(&id, 4);
    wess_apply_event_stop(id, 0, 0);
}

void wess_receive_event_ramp(void)
{
    int id;
    int releaseMs;

    wess_read_payload(&releaseMs, 4);
    wess_read_payload(&id, 4);
    wess_apply_event_stop(id, 1, releaseMs);
}
