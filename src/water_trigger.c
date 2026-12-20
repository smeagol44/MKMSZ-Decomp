#include "trigger_switch.h"

/* Water call 802EDB74. The next entry is the matched 802EE920. */
void water_apply_window_trigger(Trigger *trigger)
{
    switch (TRIGGER_SUBTYPE(trigger->flags)) {
    COMMON_TRIGGER_CASES(trigger);
    case 15:
        trigger_window.max_x = trigger_window.min_x = (u32)trigger->x << 8;
        trigger_window.x_mode = 2;
        trigger_window.field20 = trigger->field1C;
        trigger_window.field24 = trigger->field20;
        break;
    case 16:
        if (!g_player_controller->field6B0) {
            trigger_window.min_y = ((u32)field_800C2568[trigger->field1C].field4 - trigger->field20) << 8;
            trigger_window.y_mode = 1;
            trigger_window.field20 = trigger->field34;
            trigger_window.field24 = trigger->field38;
        }
        break;
    }
}
