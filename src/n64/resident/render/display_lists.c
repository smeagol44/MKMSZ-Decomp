#include "display_task.h"
#include "stage_storage.h"
#include "draw_queue.h"

extern byte *decode_cursor;
extern int D_800C2454;
extern volatile int D_8010BD0C, display_list_index;
extern void display_request_schedule(void);
extern u32 field_802C19D0;
extern volatile int pending_framebuffer;
extern volatile int D_802E7298;

int display_acquire_list(void)
{
    int slot = 0;
    /* An existing selection is reused and its command cursor reset. */
    if (display_list_index < 0) goto search;
    goto found;
got:
    display_lists[slot].available = 0;
    display_list_index = slot;
found:
    slot = display_list_index;
    decode_cursor = decode_buffer;
    D_802C18F0 = display_lists[slot].dl;
    display_lists[display_list_index].f10 = D_800C2454;
    return 0;
search:
    for (slot = 0; slot < DISPLAY_LIST_SLOTS; slot++) {
        if (display_lists[slot].available != 0) goto got;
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
    source_index = display_list_index;
    count = field_802C19D0;
    start = &display_lists[source_index];
    size_index = display_list_index;
    field_802C19D0 = count + 1;
    size = (u32)D_802C18F0 - (u32)start->dl;
    D_8010BD0C = display_list_index;
    display_list_index = -1;
    display_lists[size_index].command_bytes = size;
    display_request_schedule();
}

int display_wait_for_swap_idle(int unused) {
    while (pending_framebuffer >= 0 || D_802E7298 >= 0) ;
    return 0;
}
