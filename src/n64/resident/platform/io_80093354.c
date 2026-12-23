#include "si_access.h"

void __osSiGetAccess(void)
{
    void *token;

    if (!__osSiAccessQueueEnabled)
        si_create_access_queue();
    osRecvMesg(&__osSiAccessQueue, &token, 1);
}
