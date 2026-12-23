#include "trigger_switch.h"
#include "encounter_pose.h"
#include "bridge_state.h"
extern Controller *controller_clone_alloc(int, Process);
extern byte bridge_802F221E;
extern byte bridge_802F2224;
extern int prison_bridge_boss_active;
extern int backdrop_hidden;
extern u16 usable_key_mask;
extern Actor *encounter_actor;
extern Actor *bridge_boss_actor;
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
        backdrop_hidden = 1;
        bridge_boss_actor->flags |= 0x20;
        break;
    case 1:
        scene_objects[p->arg0].flags = 4;
        scene_objects[p->arg1].flags = 0x12;
        scene_objects[p->arg2].flags = 0x13;
        scene_objects[p->arg3].flags = 4;
        scene_objects[p->arg4].flags = 0x12;
        scene_objects[p->arg5].flags = 0x13;
        bridge_boss_actor->flags |= 0x20;
        break;
    case 2:
        scene_objects[p->arg0].flags = 0x15;
        scene_objects[p->arg1].flags = 0x16;
        scene_objects[p->arg2].flags = 0x17;
        scene_objects[p->arg3].flags = 0x15;
        scene_objects[p->arg4].flags = 0x16;
        scene_objects[p->arg5].flags = 0x17;
        bridge_boss_actor->flags |= 0x20;
        break;
    case 3:
        g_stage_selector = 3;
        bridge_802F221E = 1;
        encounter_actor->x = 0x154A79;
        encounter_actor->y = -0x500;
        field_802F2208[0] = 0;
        g_current_controller->arg0 = 0x21;
        controller_clone_alloc(0x15, bridge_boss_start_of_kind);
        p->active = 0;
        bridge_boss_actor->flags |= 0x20;
        break;
    case 4:
        if ((prison_bridge_boss_active == 0) && (bridge_802F2224 & 1)) {
            field_802F2208[0] = 2;
            field_802F220A[0] = 2;
            p->active = 0;
            bridge_swap_encounter_parts();
            encounter_actor->x = 0x2E18C6;
            encounter_actor->y = 0x400;
        }
        bridge_boss_actor->flags |= 0x20;
        break;
    case 5:
        g_stage_selector = 5;
        bridge_802F221E = 2;
        encounter_actor->x = 0x2E18C6;
        encounter_actor->y = 0x400;
        field_802F2220[0] = 0;
        g_current_controller->arg0 = 0x20;
        controller_clone_alloc(0x15, bridge_boss_start_of_kind);
        p->active = 0;
        bridge_boss_actor->flags |= 0x20;
        break;
    case 6:
        if ((prison_bridge_boss_active == 0) && (bridge_802F2224 & 2)) {
            bridge_swap_encounter_parts();
            encounter_actor->x = 0x40CB36;
            encounter_actor->y = 0x3B900;
            field_802F2220[0] = 2;
            field_802F2222[0] = 2;
            p->active = 0;
        }
        bridge_boss_actor->flags |= 0x20;
        break;
    case 7:
        if ((prison_bridge_boss_active == 0) && (bridge_802F2224 & 4)) {
            D_802E729C->field13C -= 0x140;
            field_802F2210[0] = 2;
            p->active = 0;
        }
        bridge_boss_actor->flags |= 0x20;
        break;
    case 8:
        p->active = 0;
        field_802F221C = 1;
        bridge_boss_actor->flags |= 0x20;
        break;
    case 9:
        usable_key_mask = 7;
        if ((stage_awards & 7) == 7) {
            controller_clone_alloc(0x15, bridge_lower_floor_with_object);
            p->active = 0;
            controller_clone_alloc(0x15, bridge_place_lowered_floor);
        }
        bridge_boss_actor->flags |= 0x20;
        break;
    case 10:
        g_current_controller->arg0 = 0x21;
        g_stage_selector = 7;
        bridge_802F221E = 3;
        D_802E729C->field13C += 0x140;
        encounter_actor->x = 0x40CB36;
        encounter_actor->y = 0x3B900;
        controller_clone_alloc(0x15, bridge_boss_start_of_kind);
        p->active = 0;
        bridge_boss_actor->flags |= 0x20;
        break;
    case 11:
        bridge_boss_actor->flags |= 0x20;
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
