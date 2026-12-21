#include "target_access.h"
#include "action_calls.h"
#include "trigger_switch.h"

#include "scene_playback.h"
extern Trigger *scene_trigger;
extern short field_802F20EC[], field_802F20F4[];
extern u16 field_802F2200;
extern int actor_bottom_fixed(Actor *a);
extern int actor_top_fixed(Actor *a);
extern byte field_8009F988[];
extern int func_8002E1FC(Controller *c, u16 *damage);
extern void func_80051280(void);
extern void func_800604CC(void);

#define CURRENT_TRIGGER scene_trigger[field_802F20EC[i]]
#define REGION_WORD field_80111FF8[field_802F20F4[i]].frame_index

void bridge_scan_frame_hazards(void)
{
    /* Keep the process-local stack accesses, including index reloads. */
    volatile int left, right, top, bottom, x0, x1, y0, y1, i;
    /* 8002E1FC can change this value across iterations. */
    u16 damage = 48;
    u32 child;

    for (;;) {
        field_802F2200 = 0;
        left = player_actor->x - 0x1800;
        right = player_actor->x + 0x1800;
        top = actor_top_fixed(player_actor) - ((u32)player_actor->fieldD8 << 9);
        bottom = actor_bottom_fixed(player_actor) - ((u32)player_actor->fieldD8 << 9);
        left >>= 8;
        right >>= 8;
        top >>= 8;
        bottom >>= 8;
        for (i = 0; i < 3; i++) {
            int px = player_actor->x >> 8;

            if ((px - CURRENT_TRIGGER.x < 0 ? CURRENT_TRIGGER.x - px :
                 px - CURRENT_TRIGGER.x) < 200)
                field_802F2200 |= 1 << i;
            if (REGION_WORD >= 35 && REGION_WORD < 38) {
                x0 = CURRENT_TRIGGER.x - (CURRENT_TRIGGER.width >> 1);
                x1 = CURRENT_TRIGGER.x + (CURRENT_TRIGGER.width >> 1);
                y0 = CURRENT_TRIGGER.y - CURRENT_TRIGGER.height;
                y1 = CURRENT_TRIGGER.y;
                if (right >= x0 && left <= x1 && bottom >= y0 && top <= y1 &&
                    g_player_controller->field654 != 0) {
                    player_actor->render &= 0xFFEF;
                    func_8002E1FC(g_player_controller, &damage);
                    actor_set_input_map(g_player_controller->actor, (int)field_8009F988);
                    actor_install_reaction((int)func_80051280, g_player_controller);
                    g_current_controller->args[3] = 8;
                    g_current_controller->args[2] = 0;
                    g_current_controller->arg0 = (u32)x0 << 8;
                    g_current_controller->records = (struct Pickup *)((u32)x1 << 8);
                    g_current_controller->args[0] = ((u32)y0 << 8) + 0xD800;
                    g_current_controller->args[1] = ((u32)y1 << 8) + 0xD800;
                    child = (u32)controller_clone_alloc(0x15, func_800604CC);
                    /* N64-only. The store in the wait call delay slot attempts
                     * address 0x6E0 even when the free list was empty. */
                    TARGET_DELAY_SLOT_AT(Actor *, child, 0x6E0) = player_actor;
                    controller_wait(60);
                }
            }
        }
        controller_wait(2);
    }
}
