#include "display_task.h"
#include "stage_storage.h"
#include "draw_queue.h"
extern volatile int D_80291C00;
extern byte *field_800EEB8C;
extern int D_800C2454;

int display_acquire_list(void)
{
    int slot = 0;
    /* An existing selection is reused and its command cursor reset. */
    if (D_80291C00 < 0) goto search;
    goto found;
got:
    field_802C1B38[slot].available = 0;
    D_80291C00 = slot;
found:
    slot = D_80291C00;
    field_800EEB8C = field_80112014;
    D_802C18F0 = field_802C1B38[slot].dl;
    field_802C1B38[D_80291C00].f10 = D_800C2454;
    return 0;
search:
    for (slot = 0; slot < DISPLAY_LIST_SLOTS; slot++) {
        if (field_802C1B38[slot].available != 0) goto got;
    }
    return -1;
}
