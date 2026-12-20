#include "draw_queue.h"
extern volatile int D_8010BD0C, D_80291C00;
extern void display_request_schedule(void);
extern u32 field_802C19D0;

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
