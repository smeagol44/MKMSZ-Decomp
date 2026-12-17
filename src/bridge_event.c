#include "trigger_switch.h"
extern Controller *controller_clone_alloc(int, Process);
extern byte bridge_802F221E;
extern byte bridge_802F2224;
extern int field_8009A8DC;
extern int field_8009FBF0;
extern u16 field_800C2406;
typedef struct { byte pad0[0x38]; short field38; byte pad3A[0xE]; } EventRegion;
extern EventRegion *field_80111FF8;
extern Actor *field_802C1900;
extern Actor *field_802C19C8;
extern void func_80035FC0(void);
extern void func_802F00C8(void);
extern void func_802F1D70(void);
extern short g_stage_selector;
extern u32 stage_awards;
extern void func_8006FFC8(void);
extern void func_800701D8(void);
extern void func_802F088C(void);
extern struct { byte pad0[0x13C]; int field13C; } *field_802E729C;
/* Only halfword accesses at these bases are established. Array lengths are unknown. */
extern short field_802F2208[];
extern short field_802F220A[];
extern short field_802F2210[];
extern short field_802F221A;
extern short field_802F221C;
extern short field_802F2220[];
extern short field_802F2222[];

void func_802ED888(Trigger *p)
{
    /* No direct accesses between the argument area and saved s0 at +0x30. */
    byte unused[0x20];
    switch ((p->flags & 0xFF0u) >> 4) {
    case 0:
        field_8009FBF0 = 1;
        field_802C19C8->flags |= 0x20;
        break;
    case 1:
        field_80111FF8[p->field1C].field38 = 4;
        field_80111FF8[p->field20].field38 = 0x12;
        field_80111FF8[p->field24].field38 = 0x13;
        field_80111FF8[p->field28].field38 = 4;
        field_80111FF8[p->field2C].field38 = 0x12;
        field_80111FF8[p->field30].field38 = 0x13;
        field_802C19C8->flags |= 0x20;
        break;
    case 2:
        field_80111FF8[p->field1C].field38 = 0x15;
        field_80111FF8[p->field20].field38 = 0x16;
        field_80111FF8[p->field24].field38 = 0x17;
        field_80111FF8[p->field28].field38 = 0x15;
        field_80111FF8[p->field2C].field38 = 0x16;
        field_80111FF8[p->field30].field38 = 0x17;
        field_802C19C8->flags |= 0x20;
        break;
    case 3:
        g_stage_selector = 3;
        bridge_802F221E = 1;
        field_802C1900->x = 0x154A79;
        field_802C1900->y = -0x500;
        field_802F2208[0] = 0;
        g_current_controller->arg0 = 0x21;
        controller_clone_alloc(0x15, func_800701D8);
        p->active = 0;
        field_802C19C8->flags |= 0x20;
        break;
    case 4:
        if ((field_8009A8DC == 0) && (bridge_802F2224 & 1)) {
            field_802F2208[0] = 2;
            field_802F220A[0] = 2;
            p->active = 0;
            func_8006FFC8();
            field_802C1900->x = 0x2E18C6;
            field_802C1900->y = 0x400;
        }
        field_802C19C8->flags |= 0x20;
        break;
    case 5:
        g_stage_selector = 5;
        bridge_802F221E = 2;
        field_802C1900->x = 0x2E18C6;
        field_802C1900->y = 0x400;
        field_802F2220[0] = 0;
        g_current_controller->arg0 = 0x20;
        controller_clone_alloc(0x15, func_800701D8);
        p->active = 0;
        field_802C19C8->flags |= 0x20;
        break;
    case 6:
        if ((field_8009A8DC == 0) && (bridge_802F2224 & 2)) {
            func_8006FFC8();
            field_802C1900->x = 0x40CB36;
            field_802C1900->y = 0x3B900;
            field_802F2220[0] = 2;
            field_802F2222[0] = 2;
            p->active = 0;
        }
        field_802C19C8->flags |= 0x20;
        break;
    case 7:
        if ((field_8009A8DC == 0) && (bridge_802F2224 & 4)) {
            field_802E729C->field13C -= 0x140;
            field_802F2210[0] = 2;
            p->active = 0;
        }
        field_802C19C8->flags |= 0x20;
        break;
    case 8:
        p->active = 0;
        field_802F221C = 1;
        field_802C19C8->flags |= 0x20;
        break;
    case 9:
        field_800C2406 = 7;
        if ((stage_awards & 7) == 7) {
            controller_clone_alloc(0x15, func_802F00C8);
            p->active = 0;
            controller_clone_alloc(0x15, func_802F1D70);
        }
        field_802C19C8->flags |= 0x20;
        break;
    case 10:
        g_current_controller->arg0 = 0x21;
        g_stage_selector = 7;
        bridge_802F221E = 3;
        field_802E729C->field13C += 0x140;
        field_802C1900->x = 0x40CB36;
        field_802C1900->y = 0x3B900;
        controller_clone_alloc(0x15, func_800701D8);
        p->active = 0;
        field_802C19C8->flags |= 0x20;
        break;
    case 11:
        field_802C19C8->flags |= 0x20;
        g_current_controller->arg0 = 1;
        func_80035FC0();
        break;
    case 12:
        g_stage_selector = 9;
        field_802F221A = 0;
        controller_clone_alloc(0x15, func_802F088C);
        p->active = 0;
        break;
    case 13:
        if (bridge_802F2224 & 8) {
            field_802F221A = 2;
            p->active = 0;
        }
        /* fallthrough */
    default:
        break;
    }
}
