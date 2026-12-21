#include "display_task.h"
#include "stage_storage.h"
#include "draw_queue.h"

extern byte *field_800EEB8C;
extern int D_800C2454;
extern volatile int D_8010BD0C, D_80291C00;
extern void display_request_schedule(void);
extern u32 field_802C19D0;
extern volatile int D_802E7DAC;
extern volatile int D_802E7298;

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

void display_submit_list(void)
{
    int source_index;
    register int size_index __asm__("$5");
    u32 size, count;
    DrawBuffer *start;

    /* The three volatile reads select source, destination and pending slot. */
    source_index = D_80291C00;
    count = field_802C19D0;
    start = &field_802C1B38[source_index];
    size_index = D_80291C00;
    field_802C19D0 = count + 1;
    size = (u32)D_802C18F0 - (u32)start->dl;
    D_8010BD0C = D_80291C00;
    D_80291C00 = -1;
    field_802C1B38[size_index].command_bytes = size;
    display_request_schedule();
}

int display_wait_for_swap_idle(int unused) {
    while (D_802E7DAC >= 0 || D_802E7298 >= 0) ;
    return 0;
}
