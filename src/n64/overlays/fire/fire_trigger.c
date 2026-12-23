#include "trigger_switch.h"

extern int field_8009FBE0;

/* Fire call 802EE600. The next entry is fire_script_0. */
void fire_apply_window_trigger(Trigger *trigger)
{
    switch (TRIGGER_SUBTYPE(trigger->flags)) {
    COMMON_TRIGGER_CASES(trigger);
    case 15:
        trigger_window.max_x = trigger_window.min_x = (u32)trigger->x << 8;
        trigger_window.x_mode = 1;
        trigger_window.min_angle = trigger->arg0;
        trigger_window.max_angle = trigger->arg1;
        break;
    case 16:
        if (!g_player_controller->rope_attached) {
            trigger_window.max_y = (((u32)scene_floors[trigger->arg0].y - trigger->arg1) << 8)
                                  - ((u32)field_8009FBE0 << 8);
            trigger_window.min_y = (((u32)scene_floors[trigger->arg0].y - trigger->arg1) << 8)
                                  - ((u32)field_8009FBE0 << 8);
            trigger_window.y_mode = 1;
            trigger_window.min_angle = trigger->arg6;
            trigger_window.max_angle = trigger->arg7;
        }
        break;
    case 17:
        stage_lower_bound = (u32)trigger->arg0 << 8;
        break;

    case 18:
        if ((player_actor->y >> 8) == scene_floors[trigger->arg0].y &&
            (player_actor->x >> 8) >= scene_floors[trigger->arg0].x + scene_floors[trigger->arg0].left &&
            (player_actor->x >> 8) <= scene_floors[trigger->arg0].x + scene_floors[trigger->arg0].right) {
            trigger_window.fade = 0;
            trigger_window.min_y = trigger->arg1;
        }
        break;
    }
}
