#include "si_access.h"

void si_acquire_access(void)
{
    void *token;
    /* Reload the queue address in a0 at each call on the lazy path. */
    register Queue *queue __asm__("$4");
    if (!field_800A9330) {
        field_800A9330 = 1;
        queue = &field_802ECE00;
        func_8008ECA0(queue, field_800BF270, 1);
        queue = &field_802ECE00;
        osSendMesg(queue, 0, 0);
    }
    osRecvMesg(&field_802ECE00, &token, 1);
}
