#include "pi_access.h"

void __osPiCreateAccessQueue(void)
{
    __osPiAccessQueueEnabled = 1;
    osCreateMesgQueue(&__osPiAccessQueue, field_800BF260, 1);
    osSendMesg(&__osPiAccessQueue, 0, 0);
}
