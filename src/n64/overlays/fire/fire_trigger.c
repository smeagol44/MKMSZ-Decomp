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
        trigger_window.field20 = trigger->field1C;
        trigger_window.field24 = trigger->field20;
        break;
    case 16:
        if (!g_player_controller->field6B0) {
            trigger_window.max_y = (((u32)field_800C2568[trigger->field1C].field4 - trigger->field20) << 8)
                                  - ((u32)field_8009FBE0 << 8);
            trigger_window.min_y = (((u32)field_800C2568[trigger->field1C].field4 - trigger->field20) << 8)
                                  - ((u32)field_8009FBE0 << 8);
            trigger_window.y_mode = 1;
            trigger_window.field20 = trigger->field34;
            trigger_window.field24 = trigger->field38;
        }
        break;
    case 17:
        field_802909EC = (u32)trigger->field1C << 8;
        break;

    case 18:
        if ((player_actor->y >> 8) == field_800C2568[trigger->field1C].field4 &&
            (player_actor->x >> 8) >= field_800C2568[trigger->field1C].field0 + field_800C2568[trigger->field1C].field10 &&
            (player_actor->x >> 8) <= field_800C2568[trigger->field1C].field0 + field_800C2568[trigger->field1C].field18) {
            trigger_window.field0 = 0;
            trigger_window.min_y = trigger->field20;
        }
        break;
    }
}
