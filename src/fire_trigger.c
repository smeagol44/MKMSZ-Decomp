#include "trigger_switch.h"

extern int field_8009FBE0;

/* Fire call 802EE600. The next entry is fire_script_0. */
void func_802EE970(Trigger *p)
{
    switch ((p->flags & 0xFF0u) >> 4) {
    COMMON_TRIGGER_CASES(p);
    case 15:
        trigger_window.fieldC = trigger_window.field8 = (u32)p->x << 8;
        trigger_window.field10 = 1;
        trigger_window.field20 = p->field1C;
        trigger_window.field24 = p->field20;
        break;
    case 16:
        if (!g_player_controller->field6B0) {
            trigger_window.field18 = (((u32)field_800C2568[p->field1C].field4 - p->field20) << 8)
                                  - ((u32)field_8009FBE0 << 8);
            trigger_window.field14 = (((u32)field_800C2568[p->field1C].field4 - p->field20) << 8)
                                  - ((u32)field_8009FBE0 << 8);
            trigger_window.field1C = 1;
            trigger_window.field20 = p->field34;
            trigger_window.field24 = p->field38;
        }
        break;
    case 17:
        field_802909EC = (u32)p->field1C << 8;
        break;

    case 18:
        if ((player_actor->y >> 8) == field_800C2568[p->field1C].field4 &&
            (player_actor->x >> 8) >= field_800C2568[p->field1C].field0 + field_800C2568[p->field1C].field10 &&
            (player_actor->x >> 8) <= field_800C2568[p->field1C].field0 + field_800C2568[p->field1C].field18) {
            trigger_window.field0 = 0;
            trigger_window.field14 = p->field20;
        }
        break;
    }
}
