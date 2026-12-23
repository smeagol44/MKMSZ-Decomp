#include "action_calls.h"
#include "event_region.h"

extern signed char scene_block_active[];

/* Bridge 802EF1AC passes the slot in arg0 and the two index lists in
 * the next words. Keep the slot reads on both sides of the Y update. */
#define STEP(delta, enabled)                                                    \
    scene_objects[regions[g_current_controller->arg0]].y += (u32)(delta);           \
    scene_block_active[ids[g_current_controller->arg0]] = (enabled)

void bridge_flicker_objects(void)
{
    short *regions = (short *)g_current_controller->arg1;
    short *ids = (short *)g_current_controller->args[0];

    STEP(1000, 0);
    controller_wait(5);
    STEP(-1000, 1);
    controller_wait(10);
    STEP(1000, 0);
    controller_wait(10);
    STEP(-1000, 1);
    controller_wait(20);
    STEP(1000, 0);
    controller_wait(10);
    STEP(-1000, 1);
    controller_wait(120);

    STEP(1000, 0);
    controller_wait(5);
    STEP(-1000, 1);
    controller_wait(10);
    STEP(1000, 0);
    controller_wait(10);
    STEP(-1000, 1);
    controller_wait(20);
    STEP(1000, 0);
    controller_wait(120);
    STEP(-1000, 1);
    controller_exit_current();
}
