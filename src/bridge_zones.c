#include "target_access.h"
#include "action_calls.h"
#include "trigger_switch.h"

extern Trigger *scene_trigger;
extern int actor_bottom_fixed(Actor *a);
extern int actor_top_fixed(Actor *a);
extern byte field_8009F988[];
extern int func_8002E1FC(Controller *c, u16 *damage);
extern void reaction_delayed_stumble(void);

extern short field_802F20D8[];
extern void reaction_grid_launch(void);

#define ZONE scene_trigger[field_802F20D8[i]]

void bridge_scan_contact_zones(void)
{
    volatile int left, right, top, bottom, x0, x1, y0, y1, i;
    u16 damage = 12;
    /* Test both overlap results through v0. Tied inputs carry the
     * computed flag without folding the later zero stores into s0. */
    register int miss __asm__("$16");
    int slot;
    register int result __asm__("$2");
    Controller *target;
    u32 child;

    for (;;) {
        for (i = 0; i < 10; i++) {
            left = player_actor->x - 0x1800;
            right = player_actor->x + 0x1800;
            top = actor_top_fixed(player_actor) - ((u32)player_actor->fieldD8 << 9);
            bottom = actor_bottom_fixed(player_actor) - ((u32)player_actor->fieldD8 << 9);
            left >>= 8;
            right >>= 8;
            top >>= 8;
            bottom >>= 8;
            x0 = ZONE.x - (ZONE.width >> 1) - 24;
            x1 = ZONE.x + (ZONE.width >> 1) + 24;
            y0 = ZONE.y - ZONE.height;
            y1 = ZONE.y;
            miss = 0;
            if (right < x0 || left > x1)
                miss = 1;
            if (bottom < y0 || top > y1)
                miss = 1;
            if (!g_player_controller->field654)
                miss = 1;
            result = miss;
            __asm__("" : "=r"(result) : "0"(result));
            if (!result) {
                player_actor->render &= 0xFFEF;
                func_8002E1FC(g_player_controller, &damage);
                actor_set_input_map(g_player_controller->actor, (int)field_8009F988);
                actor_install_reaction((int)reaction_delayed_stumble, g_player_controller);
                g_current_controller->args[3] = 8;
                g_current_controller->args[2] = 0;
                g_current_controller->arg0 = (u32)x0 << 8;
                g_current_controller->records = (struct Pickup *)((u32)x1 << 8);
                g_current_controller->args[0] = ((u32)y0 << 8) + 0xD800;
                g_current_controller->args[1] = ((u32)y1 << 8) + 0xD800;
                child = (u32)controller_clone_alloc(0x15, spawn_contact_burst);
                /* This first site supplies the controller word itself.
                 * The second site below supplies the other actor. */
                TARGET_DELAY_SLOT_AT(u32, child, 0x6E0) = (u32)g_player_controller;
                controller_wait(60);
            }
            for (slot = 0; slot < 2; slot++) {
                target = controller_find_masked(slot + 2, 0xFFFF);
                if (!target)
                    continue;
                left = target->actor->x - 0x1800;
                right = target->actor->x + 0x1800;
                top = actor_top_fixed(target->actor) - ((u32)target->actor->fieldD8 << 9);
                bottom = actor_bottom_fixed(target->actor) - ((u32)target->actor->fieldD8 << 9);
                left >>= 8;
                right >>= 8;
                top >>= 8;
                bottom >>= 8;
                miss = 0;
                if (right < x0 || left > x1)
                    miss = 1;
                if (bottom < y0 || top > y1)
                    miss = 1;
                if (!target->field654)
                    miss = 1;
                result = miss;
                __asm__("" : "=r"(result) : "0"(result));
                if (!result) {
                    target->actor->render &= 0xFFEF;
                    func_8002E1FC(target, &damage);
                    actor_set_input_map(g_player_controller->actor, (int)field_8009F988);
                    actor_install_reaction((int)reaction_grid_launch, target);
                    g_current_controller->args[3] = 8;
                    g_current_controller->args[2] = 0;
                    g_current_controller->arg0 = (u32)x0 << 8;
                    g_current_controller->records = (struct Pickup *)((u32)x1 << 8);
                    g_current_controller->args[0] = ((u32)y0 << 8) + 0xD800;
                    g_current_controller->args[1] = ((u32)y1 << 8) + 0xD800;
                    child = (u32)controller_clone_alloc(0x15, spawn_contact_burst);
                    TARGET_DELAY_SLOT_AT(Actor *, child, 0x6E0) = target->actor;
                    controller_wait(60);
                }
            }
        }
        controller_wait(2);
    }
}
