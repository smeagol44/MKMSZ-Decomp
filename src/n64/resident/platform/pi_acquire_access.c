#include "pi_access.h"

void pi_acquire_access(void)
{
    void *token;

    if (!field_800A8FB0)
        pi_create_access_queue();
    osRecvMesg(&field_801AE6F8, &token, 1);
}
