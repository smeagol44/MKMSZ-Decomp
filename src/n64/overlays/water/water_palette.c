#include "action_calls.h"

extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern byte *pickup_resources;
typedef struct { short index, active, size, field6; } PaletteView;
/* The actor view starts at handles + 0x80 and uses a signed index. */
extern PaletteView actor_palette_table[];

#define APPLY(id) {                                           \
    actor->palette = (id);                                    \
    actor->palette_active = actor_palette_table[(short)(id)].active; \
}

void water_cycle_actor_palettes(void)
{
    int i;
    int count = g_current_controller->arg0;
    Actor *actor = (Actor *)g_current_controller->arg1;
    int first = palette_acquire(pickup_resources + 0x4294, 256, 0);
    int second = palette_acquire(pickup_resources + 0x4318, 256, 0);
    int saved;

    controller_wait(4);
    saved = *(short *)&actor->palette;
    for (i = 0; i < count; i++) {
        APPLY(first - 0x80);
        controller_wait(2);
        APPLY(saved);
        controller_wait(2);
        APPLY(second - 0x80);
        controller_wait(2);
    }
    palette_release(first);
    palette_release(second);
    APPLY(saved);
    controller_exit_current();
}
