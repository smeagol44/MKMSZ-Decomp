#include "trigger_switch.h"
#include "event_region.h"

extern int trigger_contains_y(int, Trigger *);

extern void actor_set_input_map(Actor *, int);
extern short special_lock;
extern int D_802F297C;
extern int actor_bottom_fixed(Actor *a);
extern byte input_map_empty[];
extern int backdrop_hidden;
extern u16 usable_key_mask;
extern int gameplay_hold;
extern void fighter_wait_for_gameplay(void);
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
        backdrop_hidden = 1;
        break;
    case 1:
        scene_objects[p->arg0].flags = 4;
        scene_objects[p->arg1].flags = 8;
        scene_objects[p->arg2].flags = 6;
        scene_objects[p->arg3].flags = 5;
        scene_objects[p->arg4].flags = 5;
        if (p->arg5) scene_objects[p->arg5].flags = 4;
        if (p->arg6) scene_objects[p->arg6].flags = 8;
        if (p->arg7) scene_objects[p->arg7].flags = 4;
        break;
    case 2:
        scene_objects[p->arg0].flags = 8;
        scene_objects[p->arg1].flags = 4;
        scene_objects[p->arg2].flags = 4;
        scene_objects[p->arg3].flags = 6;
        scene_objects[p->arg4].flags = 6;
        if (p->arg5) scene_objects[p->arg5].flags = 8;
        if (p->arg6) scene_objects[p->arg6].flags = 8;
        if (p->arg7) scene_objects[p->arg7].flags = 4;
        break;
    case 3:
        field_802F2E78 = &scene_trigger[p->arg1];
        switch (p->arg2) {
        case 0: field_802F2EA0 |= 0x8000; break;
        case 1: field_802F2E60 |= 0x8000; break;
        case 2: field_802F2E6C |= 0x8000; break;
        }
        break;
    case 4:
        usable_key_mask = 2;
        if (stage_awards & 2) {
            p->active = 0;
            field_802F2E90 += 1;
            field_802F2EA0 |= 0x2000;
            field_802F2E60 |= 0x4000;
        }
        break;
    case 5:
        if (trigger_contains_y((actor_bottom_fixed(player_actor) - ((u32)player_actor->body_height << 9)) - 0x1000, p) != 0) {
            field_802F2E94 = p->x;
            field_802F2E8C = p->y - p->height;
            field_802F2EA4 = p->y;
            player_actor->draw_priority = 0xA;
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
        usable_key_mask = 1;
        if ((stage_awards & 1) && (field_802F2E9C == 0)) {
            field_802F2E88 = 1;
        }
        break;
    case 13:
        usable_key_mask = 4;
        if (stage_awards & 4) {
            field_802F2EAC = 1;
            p->active = 0;
        }
        break;
    case 14:
        if (stage_awards & 4) {
            gameplay_hold = 1;
            special_lock = 1;
            actor_set_input_map(g_player_controller->actor, (int) input_map_empty);
            install_action(g_player_controller, fighter_wait_for_gameplay);
            field_802F2E68 = 1;
            p->active = 0;
        }
        break;
    case 15:
        D_802F297C = 1;
        break;
    case 16:
        scene_objects[p->arg0].flags = 4;
        scene_objects[p->arg1].flags = 8;
        scene_objects[p->arg2].flags = 4;
        scene_objects[p->arg3].flags = 26;
        scene_objects[p->arg4].flags = 26;
        /* The second store through x is conditional in the original. */
        if (p->arg4) scene_objects[p->arg4].flags = 4;
        if (p->arg5) scene_objects[p->arg5].flags = 4;
        if (p->arg6) scene_objects[p->arg6].flags = 8;
        if (p->arg7) scene_objects[p->arg7].flags = 4;
        break;
    case 17:
        scene_objects[p->arg0].flags = 6;
        scene_objects[p->arg1].flags = 7;
        scene_objects[p->arg2].flags = 8;
        scene_objects[p->arg3].flags = 9;
        scene_objects[p->arg4].flags = 10;
        if (p->arg5) scene_objects[p->arg5].flags = 11;
        if (p->arg6) scene_objects[p->arg6].flags = 12;
        if (p->arg7) scene_objects[p->arg7].flags = 13;
        break;
    case 18:
        scene_objects[p->arg0].flags = 20;
        scene_objects[p->arg1].flags = 12;
        scene_objects[p->arg2].flags = 11;
        scene_objects[p->arg3].flags = 10;
        scene_objects[p->arg4].flags = 9;
        if (p->arg5) scene_objects[p->arg5].flags = 8;
        if (p->arg6) scene_objects[p->arg6].flags = 7;
        if (p->arg7) scene_objects[p->arg7].flags = 6;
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
        if (g_player_controller->health != 0) {
            field_802F2E84 |= 2;
        }
        break;
    case 22:
        field_802F2E84 |= 1;
        break;
    case 34:
        scene_objects[p->arg0].flags = 17;
        scene_objects[p->arg1].flags = 4;
        scene_objects[p->arg2].flags = 4;
        scene_objects[p->arg3].flags = 6;
        scene_objects[p->arg4].flags = 15;
        if (p->arg5) scene_objects[p->arg5].flags = 15;
        if (p->arg6) scene_objects[p->arg6].flags = 8;
        if (p->arg7) scene_objects[p->arg7].flags = 4;
        break;
    /* The bounded vector includes slot 64, which exits like the default. */
    case 64:
        break;
    }
}
