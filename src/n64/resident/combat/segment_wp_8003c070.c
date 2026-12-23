#include "action_calls.h"
#include "scene_trigger.h"
extern int view_scale, backdrop_hidden, gameplay_hold;
extern int stage_max_x;
extern int stage_min_x;
extern void controller_remove_masked(u16, u16);
/* The target is captured once. Each pass samples X before waiting.
 * This follows the physical slot even if its occupant changes. */
void track_actor_x_window(void)
{
    Controller *c = g_current_controller;
    int count = c->arg0;
    Actor *target = (Actor *)c->arg1;
    int lo = c->args[0];
    int hi = c->args[1];
    int saved_scale = view_scale;
    int saved = backdrop_hidden;
    int v;
    controller_remove_masked(0x1E, 0xFFFF);
    trigger_window.fade = 0;
    trigger_window.fade_step = 0x80;
    do {
        trigger_window.x_mode = 1;
        trigger_window.y_mode = 1;
        backdrop_hidden = 0;
        gameplay_hold = 1;
        v = target->x;
        if (v < lo) v = lo;
        else if (v > hi) v = hi;
        trigger_window.min_x = trigger_window.max_x = v;
        stage_max_x = v;
        stage_min_x = v;
        controller_wait(2);
    } while (count-- > 0);
    backdrop_hidden = saved;
    trigger_window.x_mode = 0;
    trigger_window.y_mode = 0;
    gameplay_hold = 0;
    view_scale = saved_scale;
    controller_exit_current();
}
