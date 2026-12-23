#include "si_access.h"

void __osSiRelAccess(void)
{
    osSendMesg(&__osSiAccessQueue, 0, 0);
}
