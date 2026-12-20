#include "si_access.h"

void si_release_access(void)
{
    osSendMesg(&field_802ECE00, 0, 0);
}
