#include "action_calls.h"
#include "trigger_switch.h"

extern Trigger *scene_trigger;
extern int scene_trigger_count, stage_min_x, stage_max_x, stage_min_y;
extern u16 usable_key_mask;
extern u16 active_items;
extern void stage_begin_scene_change(int), bridge_trigger_stub(void);
extern void bridge_dispatch_trigger_event(Trigger *), bridge_apply_window_trigger(Trigger *);

static __inline__ void dispatch(Trigger *trigger)
{
    switch ((u32)trigger->flags & TRIGGER_ROUTE_MASK) {
    case TRIGGER_ROUTE_STUB:
        bridge_trigger_stub();
        break;
    case TRIGGER_ROUTE_SKIP:
        break;
    case TRIGGER_ROUTE_EVENT:
        bridge_dispatch_trigger_event(trigger);
        break;
    case TRIGGER_ROUTE_WINDOW:
        bridge_apply_window_trigger(trigger);
        break;
    }
}

void bridge_scan_scene_triggers(void)
{
    int i, old_x_mode, old_y_mode, x_mode_changed;

    stage_lower_bound = 0xBB800;
    for (;;) {
        controller_wait(2);
        if (player_actor && player_actor->y > stage_lower_bound + 0x10000) {
            active_items = 0;
            stage_begin_scene_change(1);
        }
        trigger_window.min_x = stage_min_x;
        trigger_window.max_x = stage_max_x;
        trigger_window.min_y = stage_min_y;
        trigger_window.max_y = stage_lower_bound;
        old_x_mode = trigger_window.x_mode;
        old_y_mode = trigger_window.y_mode;
        usable_key_mask = 0;
        trigger_window.x_mode = 0;
        trigger_window.y_mode = 0;
        view_divisor_override = 0;
        view_scale_override = 0;
        for (i = 0; i < scene_trigger_count; i++) {
            if (scene_trigger[i].active && scene_trigger[i].flags && g_player_controller != 0) {
                int x = g_player_controller->actor->x >> 8;
                int y = g_player_controller->actor->y >> 8;
                if (scene_trigger[i].y >= y && y >= scene_trigger[i].y - scene_trigger[i].height) {
                    int center_x, half_width;
                    center_x = scene_trigger[i].x;
                    half_width = scene_trigger[i].width >> 1;
                    if (x >= center_x - half_width && center_x + half_width >= x)
                        dispatch(&scene_trigger[i]);
                }
            }
        }
        /* Keep this comparison separate. Both later reads observe the post-scan window. */
        x_mode_changed = old_x_mode != trigger_window.x_mode;
        if (x_mode_changed && trigger_window.fade == 0x400 && trigger_window.x_mode == 1)
            trigger_window.fade = 0;
        if (old_y_mode != trigger_window.y_mode && trigger_window.y_mode == 1 && trigger_window.fade > 0x300)
            trigger_window.fade = 0;
    }
}
