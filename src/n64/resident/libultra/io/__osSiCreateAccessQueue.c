#include "si_access.h"

void __osSiCreateAccessQueue(void)
{
    __osSiAccessQueueEnabled = 1;
    osCreateMesgQueue(&__osSiAccessQueue, field_800BF270, 1);
    osSendMesg(&__osSiAccessQueue, 0, 0);
}
