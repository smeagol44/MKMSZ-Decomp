#include "trigger_switch.h"
#include "encounter_pose.h"
#include "bridge_state.h"
extern Controller *controller_clone_alloc(int, Process);
extern byte bridge_802F221E;
extern byte bridge_802F2224;
extern int field_8009A8DC;
extern int field_8009FBF0;
extern u16 field_800C2406;
extern Actor *field_802C1900;
extern Actor *field_802C19C8;
extern void transition_to_mapped_stage(void);
extern void bridge_lower_floor_with_object(void);
extern void bridge_place_lowered_floor(void);
extern short g_stage_selector;
extern u32 stage_awards;
extern void bridge_boss_start_of_kind(void);
extern void bridge_boss_start(void);
/* Only halfword accesses at these bases are established. Array lengths are unknown. */
extern short field_802F2208[];
extern short field_802F220A[];
extern short field_802F2210[];
extern short field_802F221A;
extern short field_802F221C;
extern short field_802F2220[];
extern short field_802F2222[];

void bridge_dispatch_trigger_event(Trigger *p)
{
    /* No direct accesses between the argument area and saved s0 at +0x30. */
    byte unused[0x20];
    switch (TRIGGER_SUBTYPE(p->flags)) {
    case 0:
        field_8009FBF0 = 1;
        field_802C19C8->flags |= 0x20;
        break;
    case 1:
        scene_objects[p->field1C].field38 = 4;
        scene_objects[p->field20].field38 = 0x12;
        scene_objects[p->field24].field38 = 0x13;
        scene_objects[p->field28].field38 = 4;
        scene_objects[p->field2C].field38 = 0x12;
        scene_objects[p->field30].field38 = 0x13;
        field_802C19C8->flags |= 0x20;
        break;
    case 2:
        scene_objects[p->field1C].field38 = 0x15;
        scene_objects[p->field20].field38 = 0x16;
        scene_objects[p->field24].field38 = 0x17;
        scene_objects[p->field28].field38 = 0x15;
        scene_objects[p->field2C].field38 = 0x16;
        scene_objects[p->field30].field38 = 0x17;
        field_802C19C8->flags |= 0x20;
        break;
    case 3:
        g_stage_selector = 3;
        bridge_802F221E = 1;
        field_802C1900->x = 0x154A79;
        field_802C1900->y = -0x500;
        field_802F2208[0] = 0;
        g_current_controller->arg0 = 0x21;
        controller_clone_alloc(0x15, bridge_boss_start_of_kind);
        p->active = 0;
        field_802C19C8->flags |= 0x20;
        break;
    case 4:
        if ((field_8009A8DC == 0) && (bridge_802F2224 & 1)) {
            field_802F2208[0] = 2;
            field_802F220A[0] = 2;
            p->active = 0;
            bridge_swap_encounter_parts();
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
        controller_clone_alloc(0x15, bridge_boss_start_of_kind);
        p->active = 0;
        field_802C19C8->flags |= 0x20;
        break;
    case 6:
        if ((field_8009A8DC == 0) && (bridge_802F2224 & 2)) {
            bridge_swap_encounter_parts();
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
            D_802E729C->field13C -= 0x140;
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
            controller_clone_alloc(0x15, bridge_lower_floor_with_object);
            p->active = 0;
            controller_clone_alloc(0x15, bridge_place_lowered_floor);
        }
        field_802C19C8->flags |= 0x20;
        break;
    case 10:
        g_current_controller->arg0 = 0x21;
        g_stage_selector = 7;
        bridge_802F221E = 3;
        D_802E729C->field13C += 0x140;
        field_802C1900->x = 0x40CB36;
        field_802C1900->y = 0x3B900;
        controller_clone_alloc(0x15, bridge_boss_start_of_kind);
        p->active = 0;
        field_802C19C8->flags |= 0x20;
        break;
    case 11:
        field_802C19C8->flags |= 0x20;
        g_current_controller->arg0 = 1;
        transition_to_mapped_stage();
        break;
    case 12:
        g_stage_selector = 9;
        field_802F221A = 0;
        controller_clone_alloc(0x15, bridge_boss_start);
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
