#include "trigger_switch.h"

/* Water call 802EDB74. The next entry is the matched 802EE920. */
void func_802EE624(Trigger *p)
{
    switch ((p->flags & 0xFF0u) >> 4) {
    COMMON_TRIGGER_CASES(p);
    case 15:
        trigger_window.fieldC = trigger_window.field8 = (u32)p->x << 8;
        trigger_window.field10 = 2;
        trigger_window.field20 = p->field1C;
        trigger_window.field24 = p->field20;
        break;
    case 16:
        if (!g_player_controller->field6B0) {
            trigger_window.field14 = ((u32)field_800C2568[p->field1C].field4 - p->field20) << 8;
            trigger_window.field1C = 1;
            trigger_window.field20 = p->field34;
            trigger_window.field24 = p->field38;
        }
        break;
    }
}
