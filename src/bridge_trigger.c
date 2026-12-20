#include "trigger_switch.h"

/* Bridge call 802ED7D4. The next function is cloned at 802ED328. */
void bridge_apply_window_trigger(Trigger *trigger)
{
    switch (TRIGGER_SUBTYPE(trigger->flags)) {
    COMMON_TRIGGER_CASES(trigger);
    case 15:
        trigger_window.max_x = trigger_window.min_x = (u32)trigger->x << 8;
        trigger_window.x_mode = 1;
        trigger_window.field20 = trigger->field1C;
        trigger_window.field24 = trigger->field20;
        break;
    case 16:
        if (!g_player_controller->field6B0) {
            trigger_window.max_y = ((u32)field_800C2568[trigger->field1C].field4 - trigger->field20) << 8;
            trigger_window.min_y = ((u32)field_800C2568[trigger->field1C].field4 - trigger->field20) << 8;
            trigger_window.y_mode = 1;
            trigger_window.field20 = trigger->field34;
            trigger_window.field24 = trigger->field38;
        }
        break;
    case 17:
        field_802909EC = (u32)trigger->field1C << 8;
        break;
    }
}
