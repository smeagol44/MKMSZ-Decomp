#include "audio_read.h"
extern void wess_apply_event_resume(int);

void wess_receive_event_resume(void)
{
    int id;

    wess_read_payload(&id, 4);
    wess_apply_event_resume(id);
}
