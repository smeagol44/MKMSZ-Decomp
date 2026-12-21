#include "action_calls.h"
#include "scene_trigger.h"
extern int view_scale, field_8009FBF0, field_800EEC1C;
extern int D_801AE43C;
extern int D_800BF2E0;
extern void controller_remove_masked(u16, u16);
/* The target is captured once. Each pass samples X before waiting.
 * This follows the physical slot even if its occupant changes. */
void track_actor_x_window(void)
{
    Controller *c = g_current_controller;
    int count = c->arg0;
    Actor *target = (Actor *)c->records;
    int lo = c->args[0];
    int hi = c->args[1];
    int saved_scale = view_scale;
    int saved = field_8009FBF0;
    int v;
    controller_remove_masked(0x1E, 0xFFFF);
    trigger_window.field0 = 0;
    trigger_window.field4 = 0x80;
    do {
        trigger_window.x_mode = 1;
        trigger_window.y_mode = 1;
        field_8009FBF0 = 0;
        field_800EEC1C = 1;
        v = target->x;
        if (v < lo) v = lo;
        else if (v > hi) v = hi;
        trigger_window.min_x = trigger_window.max_x = v;
        D_801AE43C = v;
        D_800BF2E0 = v;
        controller_wait(2);
    } while (count-- > 0);
    field_8009FBF0 = saved;
    trigger_window.x_mode = 0;
    trigger_window.y_mode = 0;
    field_800EEC1C = 0;
    view_scale = saved_scale;
    controller_exit_current();
}
