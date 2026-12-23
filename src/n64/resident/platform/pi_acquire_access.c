#include "pi_access.h"

void __osPiGetAccess(void)
{
    void *token;

    if (!__osPiAccessQueueEnabled)
        pi_create_access_queue();
    osRecvMesg(&__osPiAccessQueue, &token, 1);
}
