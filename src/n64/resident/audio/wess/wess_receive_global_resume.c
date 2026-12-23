#include "audio_read.h"
extern void wess_apply_global_resume(int);

void wess_receive_global_resume(void)
{
    int restartVoices;

    wess_read_payload(&restartVoices, 4);
    wess_apply_global_resume(restartVoices);
}
