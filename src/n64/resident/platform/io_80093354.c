#include "si_access.h"

void si_acquire_access(void)
{
    void *token;

    if (!field_800A9330)
        si_create_access_queue();
    osRecvMesg(&field_802ECE00, &token, 1);
}
