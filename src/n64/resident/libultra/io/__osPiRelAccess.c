#include "pi_access.h"

void __osPiRelAccess(void)
{
    osSendMesg(&__osPiAccessQueue, 0, 0);
}
