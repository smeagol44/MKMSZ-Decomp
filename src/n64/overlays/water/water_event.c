#include "trigger_switch.h"
#include "event_region.h"

extern int trigger_contains_y(int, Trigger *);

extern void actor_set_input_map(Actor *, int);
extern short field_800BF308;
extern int D_802F297C;
extern int actor_bottom_fixed(Actor *a);
extern byte field_8009F988[];
extern int field_8009FBF0;
extern u16 field_800C2406;
extern int field_800EEC1C;
extern void func_80028DEC(void);
extern Trigger *scene_trigger;
extern u32 stage_awards;
extern signed char water_802F2980;
extern int field_802F2E60;
extern int field_802F2E68;
extern int field_802F2E6C;
extern int field_802F2E74;
extern Trigger *field_802F2E78;
extern int field_802F2E84;
extern int field_802F2E88;
extern int field_802F2E8C;
extern int field_802F2E90;
extern int field_802F2E94;
extern int field_802F2E9C;
extern int field_802F2EA0;
extern int field_802F2EA4;
extern int field_802F2EAC;

void water_dispatch_trigger_event(Trigger *p)
{
    /* No direct stack references between +0x10 and saved s0 at +0x30. */
    byte unused[0x20];

    switch (TRIGGER_SUBTYPE(p->flags)) {
    case 0:
        field_8009FBF0 = 1;
        break;
    case 1:
        field_80111FF8[p->field1C].field38 = 4;
        field_80111FF8[p->field20].field38 = 8;
        field_80111FF8[p->field24].field38 = 6;
        field_80111FF8[p->field28].field38 = 5;
        field_80111FF8[p->field2C].field38 = 5;
        if (p->field30) field_80111FF8[p->field30].field38 = 4;
        if (p->field34) field_80111FF8[p->field34].field38 = 8;
        if (p->field38) field_80111FF8[p->field38].field38 = 4;
        break;
    case 2:
        field_80111FF8[p->field1C].field38 = 8;
        field_80111FF8[p->field20].field38 = 4;
        field_80111FF8[p->field24].field38 = 4;
        field_80111FF8[p->field28].field38 = 6;
        field_80111FF8[p->field2C].field38 = 6;
        if (p->field30) field_80111FF8[p->field30].field38 = 8;
        if (p->field34) field_80111FF8[p->field34].field38 = 8;
        if (p->field38) field_80111FF8[p->field38].field38 = 4;
        break;
    case 3:
        field_802F2E78 = &scene_trigger[p->field20];
        switch (p->field24) {
        case 0: field_802F2EA0 |= 0x8000; break;
        case 1: field_802F2E60 |= 0x8000; break;
        case 2: field_802F2E6C |= 0x8000; break;
        }
        break;
    case 4:
        field_800C2406 = 2;
        if (stage_awards & 2) {
            p->active = 0;
            field_802F2E90 += 1;
            field_802F2EA0 |= 0x2000;
            field_802F2E60 |= 0x4000;
        }
        break;
    case 5:
        if (trigger_contains_y((actor_bottom_fixed(player_actor) - ((u32)player_actor->fieldD8 << 9)) - 0x1000, p) != 0) {
            field_802F2E94 = p->x;
            field_802F2E8C = p->y - p->height;
            field_802F2EA4 = p->y;
            player_actor->fieldEC = 0xA;
            player_actor->render |= 0x800;
        }
        break;
    case 7:
        if (water_802F2980 != 0) {
            p->active = 0;
            field_802F2E6C |= 0x2000;
        }
        break;
    case 8:
        if (!field_802F2E9C && (stage_awards & 15) == 1 && !water_802F2980) {
            scene_trigger[96].active = 1;
            field_802F2E6C |= 0x4000;
            p->active = 0;
        }
        break;
    case 9:
        if (stage_awards & 4) {
            p->active = 0;
        }
        break;
    case 10:
        if (stage_awards & 2) {
            p->active = 0;
            break;
        }
        field_800C2406 = 1;
        if ((stage_awards & 1) && (field_802F2E9C == 0)) {
            field_802F2E88 = 1;
        }
        break;
    case 13:
        field_800C2406 = 4;
        if (stage_awards & 4) {
            field_802F2EAC = 1;
            p->active = 0;
        }
        break;
    case 14:
        if (stage_awards & 4) {
            field_800EEC1C = 1;
            field_800BF308 = 1;
            actor_set_input_map(g_player_controller->actor, (int) field_8009F988);
            install_action(g_player_controller, func_80028DEC);
            field_802F2E68 = 1;
            p->active = 0;
        }
        break;
    case 15:
        D_802F297C = 1;
        break;
    case 16:
        field_80111FF8[p->field1C].field38 = 4;
        field_80111FF8[p->field20].field38 = 8;
        field_80111FF8[p->field24].field38 = 4;
        field_80111FF8[p->field28].field38 = 26;
        field_80111FF8[p->field2C].field38 = 26;
        /* The second store through field2C is conditional in the original. */
        if (p->field2C) field_80111FF8[p->field2C].field38 = 4;
        if (p->field30) field_80111FF8[p->field30].field38 = 4;
        if (p->field34) field_80111FF8[p->field34].field38 = 8;
        if (p->field38) field_80111FF8[p->field38].field38 = 4;
        break;
    case 17:
        field_80111FF8[p->field1C].field38 = 6;
        field_80111FF8[p->field20].field38 = 7;
        field_80111FF8[p->field24].field38 = 8;
        field_80111FF8[p->field28].field38 = 9;
        field_80111FF8[p->field2C].field38 = 10;
        if (p->field30) field_80111FF8[p->field30].field38 = 11;
        if (p->field34) field_80111FF8[p->field34].field38 = 12;
        if (p->field38) field_80111FF8[p->field38].field38 = 13;
        break;
    case 18:
        field_80111FF8[p->field1C].field38 = 20;
        field_80111FF8[p->field20].field38 = 12;
        field_80111FF8[p->field24].field38 = 11;
        field_80111FF8[p->field28].field38 = 10;
        field_80111FF8[p->field2C].field38 = 9;
        if (p->field30) field_80111FF8[p->field30].field38 = 8;
        if (p->field34) field_80111FF8[p->field34].field38 = 7;
        if (p->field38) field_80111FF8[p->field38].field38 = 6;
        break;
    case 19:
        if ((water_802F2980 != 0) && !(field_802F2E6C & 0x7FFF) && (field_802F2E9C == 0)) {
            field_802F2E88 = 1;
            scene_trigger[96].active = 0;
            p->active = 0;
        }
        break;
    case 20:
        if (field_802F2E74 & 1) {
            field_802F2E74 |= 2;
            p->active = 0;
            scene_trigger[74].active = 0;
            scene_trigger[6].active = 0;
        }
        break;
    case 21:
        if (g_player_controller->field654 != 0) {
            field_802F2E84 |= 2;
        }
        break;
    case 22:
        field_802F2E84 |= 1;
        break;
    case 34:
        field_80111FF8[p->field1C].field38 = 17;
        field_80111FF8[p->field20].field38 = 4;
        field_80111FF8[p->field24].field38 = 4;
        field_80111FF8[p->field28].field38 = 6;
        field_80111FF8[p->field2C].field38 = 15;
        if (p->field30) field_80111FF8[p->field30].field38 = 15;
        if (p->field34) field_80111FF8[p->field34].field38 = 8;
        if (p->field38) field_80111FF8[p->field38].field38 = 4;
        break;
    /* The bounded vector includes slot 64, which exits like the default. */
    case 64:
        break;
    }
}
