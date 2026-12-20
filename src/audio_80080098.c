#include "audio_read.h"
extern void wess_apply_event_pause(int, int);

void wess_receive_event_pause(void)
{
    int id;
    int mode;

    wess_read_payload(&id, 4);
    wess_read_payload(&mode, 4);
    wess_apply_event_pause(id, mode);
}
