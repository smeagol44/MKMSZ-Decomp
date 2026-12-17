#include "trigger_switch.h"

extern int field_80111DF0[4];

/* Wind call at 802EE96C in wind_c.c. The next entry is cloned at 802ED320. */
void func_802EF774(Trigger *p)
{
    switch ((p->flags & 0xFF0u) >> 4) {
    case 0:
        field_8009A914 = 0;
        view_scale = 0x200;
        break;
    case 1:
        trigger_window.field14 = ((u32)p->y << 8) - ((u32)p->height << 7);
        trigger_window.field18 = 0x7FFF0000;
        trigger_window.field1C = 1;
        break;
    case 2:
        field_802C0D60.x = p->x;
        field_802C0D60.width = p->width;
        field_802C0D60.flags = p->flags;
        break;
    case 3:
        field_8009A914 = 1;
        break;
    case 4:
        field_8009FBF8 = 1;
        field_8009FBF4 = p->field1C;
        field_8009FBFC = p->field20;
        break;
    case 5:
        trigger_window.fieldC = (u32)p->x << 8;
        trigger_window.field10 = 1;
        trigger_window.field20 = p->field1C;
        trigger_window.field24 = p->field20;
        break;
    case 6:
        trigger_window.field8 = (u32)p->x << 8;
        trigger_window.field10 = 1;
        trigger_window.field20 = p->field1C;
        trigger_window.field24 = p->field20;
        break;
    case 7:
        trigger_window.field18 = ((u32)p->y - p->height) << 8;
        trigger_window.field14 = 0x90000000;
        trigger_window.field1C = 1;
        trigger_window.field20 = p->field1C;
        trigger_window.field24 = p->field20;
        break;
    case 8:
        trigger_window.field18 = (u32)p->y << 8;
        trigger_window.field14 = 0x90000000;
        trigger_window.field1C = 1;
        trigger_window.field20 = p->field1C;
        trigger_window.field24 = p->field20;
        break;
    case 9:
        field_8009FC08 = 1;
        field_8009FC04 = p->field1C;
        field_8009FC0C = p->field20;
        break;
    case 10:
        if ((p->field1C - view_scale < 0 ? view_scale - p->field1C : p->field1C - view_scale) > 16) {
            field_8009FC08 = 1;
            field_8009FC10 = field_8009FC04 = p->field1C;
            field_8009FC0C = p->field20;
        }
        break;
    case 11:
        trigger_window.fieldC = ((u32)p->x + (p->width >> 1)) << 8;
        trigger_window.field10 = 1;
        trigger_window.field20 = p->field1C;
        trigger_window.field24 = p->field20;
        break;
    case 12:
        trigger_window.field8 = ((u32)p->x - (p->width >> 1)) << 8;
        trigger_window.field10 = 1;
        trigger_window.field20 = p->field1C;
        trigger_window.field24 = p->field20;
        break;
    case 14:
        /* The conditional adjustment really is followed by a zero store. */
        if (field_80111DF0[2] < -8)
            field_80111DF0[2] += 8;
        else if (field_80111DF0[2] > 8)
            field_80111DF0[2] -= 8;
        field_80111DF0[2] = 0;
        if ((field_80111DF0[0] -= 8) < 0)
            field_80111DF0[0] = 0;
        break;
    case 15:
        trigger_window.field18 = ((u32)field_800C2568[p->field1C].field4 - p->field20) << 8;
        trigger_window.field14 = ((u32)field_800C2568[p->field1C].field4 - p->field20) << 8;
        trigger_window.field1C = 1;
        trigger_window.field20 = p->field34;
        trigger_window.field24 = p->field38;
        break;
    }
}
