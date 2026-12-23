#include "action_calls.h"
#include "target_access.h"

extern Actor *encounter_actor;
extern byte field_800B12DC[];
extern int random_uniform(unsigned int);
extern void controller_swap(Controller *, Controller *);
extern void effect_create_actor(int, byte *, int, int, int, int);

enum { DUST_LIFT = 0xA00, DUST_GROUP = 5 };

/* effect_create_actor publishes its result in +6E0 and can leave it zero.
 * The store is made anyway. */
#define CREATE_DUST(distance) { \
    int x = encounter_actor->x; \
    effect_create_actor(3, field_800B12DC, \
                        !(encounter_actor->render & 0x10) ? x - (distance) : x + (distance), \
                        encounter_actor->y + lift, 0, 0); \
    TARGET_RECORD(Actor, g_current_controller->actor)->velocity_y = -0x1F400; \
}

/* Raise one puff at the near distance in front of the boss, then more at
 * random distances up to the far one, with a pause after every fifth.
 * Each fifth also moves the near puff's controller. Any style other than
 * the two below uses the caller's s1, s6 and s4 as they arrive. */
void boss_spawn_dust_line(void)
{
    register int near_in __asm__("$17");
    register int far_in __asm__("$22");
    register int count_in __asm__("$20");
    int nearest, farthest, count, i, lift;
    Actor *first;

    __asm__("" : "=r"(near_in), "=r"(far_in), "=r"(count_in));
    nearest = near_in;
    farthest = far_in;
    count = count_in;
    if (g_current_controller->args[6] == 0x42) {
        nearest = 0x12C00;
        farthest = 0x1F400;
        count = 10;
    }
    if (g_current_controller->args[6] == 0x45) {
        nearest = 0x3200;
        farthest = 0x1F400;
        count = 10;
    }
    lift = DUST_LIFT;
    g_current_controller->actor = 0;
    CREATE_DUST(nearest)
    first = g_current_controller->actor;
    g_current_controller->args[6] = (u32)g_current_controller->next;
    for (i = 0; i < count; i++) {
        int distance;

        g_current_controller->actor = first;
        distance = nearest + random_uniform(farthest - nearest);
        CREATE_DUST(distance)
        if ((i + 1) % DUST_GROUP == 0) {
            controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
            controller_wait(10);
            g_current_controller->actor = 0;
            CREATE_DUST(nearest)
            first = g_current_controller->actor;
            g_current_controller->args[6] = (u32)g_current_controller->next;
        }
    }
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
    controller_exit_current();
}
