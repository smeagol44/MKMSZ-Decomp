#include "trigger_switch.h"

/* Bridge call 802ED7D4. The next function is cloned at 802ED328. */
void func_802EDDCC(Trigger *p)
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
            trigger_window.field18 = ((u32)field_800C2568[p->field1C].field4 - p->field20) << 8;
            trigger_window.field14 = ((u32)field_800C2568[p->field1C].field4 - p->field20) << 8;
            trigger_window.field1C = 1;
            trigger_window.field20 = p->field34;
            trigger_window.field24 = p->field38;
        }
        break;
    case 17:
        field_802909EC = (u32)p->field1C << 8;
        break;
    }
}
