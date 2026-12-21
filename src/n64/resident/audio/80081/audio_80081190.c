#include "audio_read.h"
extern void wess_apply_tag_stop(int, int, int);

void wess_receive_tag_stop(void)
{
    int tag;

    wess_read_payload(&tag, 4);
    wess_apply_tag_stop(tag, 0, 0);
}

void wess_receive_tag_ramp(void)
{
    int tag;
    int releaseMs;

    wess_read_payload(&releaseMs, 4);
    wess_read_payload(&tag, 4);
    wess_apply_tag_stop(tag, 1, releaseMs);
}
