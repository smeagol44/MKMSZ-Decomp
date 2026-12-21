#include "action_calls.h"
#include "fire_wall.h"
#include "target_access.h"

extern int actor_top_fixed(Actor *), actor_bottom_fixed(Actor *);
extern int func_8002E1FC(Controller *, u16 *);
extern void reaction_delayed_stumble(void), reaction_airborne_launch(void);
extern void func_80064C18(int, int, int);

#define WALL field_802E729C[field_802F10D0[i]]

/* Keep both calls on each side. Factoring them after the render
 * update changes branch layout on GCC 2.7.2. */
#define WALL_HIT(reaction) { \
    if (box_left + 24 < WALL.x) { \
        other->actor->render &= ~0x10; \
        func_8002E1FC(other, &damage); \
        actor_install_reaction((int)reaction, other); \
    } else { \
        other->actor->render |= 0x10; \
        func_8002E1FC(other, &damage); \
        actor_install_reaction((int)reaction, other); \
    } \
}

void fire_scan_opponent_walls(void)
{
    /* Individual stack loads, including the second test of box_top. */
    volatile int box_left, box_right, box_top, box_bottom;
    volatile int zone_left, zone_right, zone_top, zone_bottom;
    volatile int i;
    /* Damage reductions persist through subsequent waits and opponents. */
    u16 damage = 12;
    Controller *other;

    for (;;) {
        other = controller_find_masked(2, 0xFFFF);
        if (other) {
            box_left = other->actor->x - 0x1800;
            box_right = other->actor->x + 0x1800;
            box_top = actor_top_fixed(other->actor) - other->actor->fieldD8 * 512;
            box_bottom = actor_bottom_fixed(other->actor) - other->actor->fieldD8 * 512;
            box_left >>= 8;
            box_right >>= 8;
            box_top >>= 8;
            box_bottom >>= 8;

            for (i = 0; i < 7; i++) {
                zone_left = WALL.x - 42;
                zone_right = WALL.x + 42;
                zone_top = WALL.y - 42;
                zone_bottom = WALL.y;
                if (box_right >= zone_left && box_left <= zone_right &&
                    box_bottom >= zone_top && box_top <= zone_bottom && other->field654) {
                    if ((box_bottom >= zone_bottom && box_top <= zone_top) || box_top > zone_bottom) {
                        WALL_HIT(reaction_delayed_stumble);
                    } else {
                        WALL_HIT(reaction_airborne_launch);
                    }
                    func_80064C18(0x146, 0, 64);
                    g_current_controller->args[3] = 8;
                    g_current_controller->args[2] = 0;
                    g_current_controller->arg0 = zone_left * 256;
                    g_current_controller->records = (struct Pickup *)(zone_right * 256);
                    g_current_controller->args[0] = zone_top * 256 + 0xD800;
                    g_current_controller->args[1] = zone_bottom * 256 + 0xD800;
                    /* A failed effect clone still attempts the player pointer store. */
                    TARGET_DELAY_SLOT_AT(Actor *, controller_clone_alloc(0x35, spawn_contact_burst), 0x6E0) =
                        player_actor;
                    controller_wait(60);
                }
            }
        }
        controller_wait(2);
    }
}
