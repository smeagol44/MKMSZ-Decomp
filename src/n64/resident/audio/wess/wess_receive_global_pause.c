#include "audio_read.h"
extern void wess_apply_global_pause(int, int);

void wess_receive_global_pause(void)
{
    int mode;
    int rememberMask;

    wess_read_payload(&mode, 4);
    wess_read_payload(&rememberMask, 4);
    wess_apply_global_pause(mode, rememberMask);
}
