#include "trigger_switch.h"

/* Water call 802EDB74. The next entry is the matched 802EE920. */
void water_apply_window_trigger(Trigger *trigger)
{
    switch (TRIGGER_SUBTYPE(trigger->flags)) {
    COMMON_TRIGGER_CASES(trigger);
    case 15:
        trigger_window.max_x = trigger_window.min_x = (u32)trigger->x << 8;
        trigger_window.x_mode = 2;
        trigger_window.min_angle = trigger->arg0;
        trigger_window.max_angle = trigger->arg1;
        break;
    case 16:
        if (!g_player_controller->rope_attached) {
            trigger_window.min_y = ((u32)scene_floors[trigger->arg0].y - trigger->arg1) << 8;
            trigger_window.y_mode = 1;
            trigger_window.min_angle = trigger->arg6;
            trigger_window.max_angle = trigger->arg7;
        }
        break;
    }
}
