#include "action_calls.h"
#include "trigger_switch.h"
#include "fire.h"

extern Trigger *scene_trigger;
extern int scene_trigger_count, backdrop_hidden, stage_min_x, stage_max_x, stage_min_y;
extern u16 usable_key_mask;
extern short field_802F18F8; /* only ever cleared in Fire */
extern void stage_begin_scene_change(int), fire_trigger_stub(void);
extern void fire_dispatch_trigger_event(Trigger *), fire_apply_window_trigger(Trigger *);

void fire_scan_scene_triggers(void)
{
    int i, old_x_mode, old_y_mode;

    int count = scene_trigger_count;

    /* Stock counts through the initial trigger list before the first wait. */
    for (i = 0; i < count; i++)
        ;
    for (;;) {
        controller_wait(2);
        if (player_actor && player_actor->y > stage_lower_bound + 0x40000)
            stage_begin_scene_change(5);
        trigger_window.min_x = stage_min_x;
        trigger_window.max_x = stage_max_x;
        trigger_window.min_y = stage_min_y;
        trigger_window.max_y = stage_lower_bound;
        old_x_mode = trigger_window.x_mode;
        old_y_mode = trigger_window.y_mode;
        usable_key_mask = 0;
        fire_on_hot_floor = 0;
        fire_flame_cycle_enabled = 0;
        fire_jet_count = 0;
        trigger_window.x_mode = 0;
        trigger_window.y_mode = 0;
        view_divisor_override = 0;
        view_scale_override = 0;
        backdrop_hidden = 0;
        for (i = 0; i < scene_trigger_count; i++) {
            if (scene_trigger[i].active && scene_trigger[i].flags && g_player_controller != 0) {
                int x = g_player_controller->actor->x >> 8;
                int y = g_player_controller->actor->y >> 8;
                int limit, z;

                if ((scene_trigger[i].flags & 0xFFF) == 0x50) {
                    if (scene_trigger[i].height > scene_trigger[i].width)
                        limit = scene_trigger[i].height >> 1;
                    else
                        limit = scene_trigger[i].width >> 1;
                } else if (scene_trigger[i].height < scene_trigger[i].width)
                    limit = scene_trigger[i].height >> 1;
                else
                    limit = scene_trigger[i].width >> 1;
                z = g_player_controller->actor->z >> 8;
                if (((z - scene_trigger[i].z) < 0 ? scene_trigger[i].z - z : z - scene_trigger[i].z) > limit)
                    continue;
                if (scene_trigger[i].y >= y && y >= scene_trigger[i].y - scene_trigger[i].height) {
                    int half_width;
                    /* limit is reused for the trigger x; a separate local changes the registers. */
                    limit = scene_trigger[i].x;
                    half_width = scene_trigger[i].width >> 1;
                    if (x >= limit - half_width && limit + half_width >= x) {
                        switch ((u32)scene_trigger[i].flags & TRIGGER_ROUTE_MASK) {
                        case TRIGGER_ROUTE_STUB:
                            fire_trigger_stub();
                            break;
                        case TRIGGER_ROUTE_SKIP:
                            break;
                        case TRIGGER_ROUTE_EVENT:
                            fire_dispatch_trigger_event(&scene_trigger[i]);
                            break;
                        case TRIGGER_ROUTE_WINDOW:
                            fire_apply_window_trigger(&scene_trigger[i]);
                            break;
                        }
                    }
                }
            }
        }
        if (old_x_mode != trigger_window.x_mode && trigger_window.fade == 0x400 && trigger_window.x_mode == 1)
            trigger_window.fade = 0;
        if (old_y_mode != trigger_window.y_mode && trigger_window.y_mode == 1 && trigger_window.fade > 0x300)
            trigger_window.fade = 0;
        if (!fire_on_hot_floor && field_802F18F8)
            field_802F18F8 = 0;
    }
}
