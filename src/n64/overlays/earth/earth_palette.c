#include "action_calls.h"
#include "palette_slots.h"

extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern byte *pickup_resources;

/* The linked handles base is 80290600. Keep the address constant so GCC
 * folds the bias. The draw selector -128 maps to the first handle when
 * the stock exhausted search returns zero. */
#define PALETTE_HANDLES ((PaletteHandle *)0x80290600u)
#define APPLY(selector) { \
    actor->palette = (selector); \
    actor->palette_active = PALETTE_HANDLES[(short)(selector) + PALETTE_BIAS].active; \
}

void earth_cycle_actor_palettes(void)
{
    int first, second;
    int cycles, i;
    Actor *actor;
    int saved;

    cycles = g_current_controller->arg0;
    actor = (Actor *)g_current_controller->arg1;
    first = palette_acquire(pickup_resources + 0x4488, 256, 0);
    second = palette_acquire(pickup_resources + 0x450C, 256, 0);
    saved = *(short *)&actor->palette;
    for (i = 0; i < cycles; i++) {
        APPLY(first - PALETTE_BIAS);
        controller_wait(2);
        APPLY(saved);
        controller_wait(2);
        APPLY(second - PALETTE_BIAS);
        controller_wait(2);
    }
    palette_release(first);
    palette_release(second);
    APPLY(saved);
    controller_exit_current();
}
