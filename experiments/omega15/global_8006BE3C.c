/* Near miss, not production. 652 of 648 bytes. The s5 and s7 roles and the
 * loop registers still differ. See docs/campaigns/omega/15/omega15.md. */
#include "action_calls.h"
#include "target_access.h"
extern Actor *field_802C1900;
extern byte field_800B12DC[];
extern int random_uniform(unsigned int);
extern void controller_swap(Controller *, Controller *);
extern void effect_create_actor(int, byte *, int, int, int, int);

#define SOURCE field_802C1900
#define OWN TARGET_RECORD(Actor, g_current_controller->actor)
#define CREATE(distance) { \
    byte *colors = field_800B12DC; \
    int x = SOURCE->x; \
    if (!(SOURCE->render & 0x10)) x -= distance; else x += distance; \
    effect_create_actor(3, colors, x, SOURCE->y + lift, 0, 0); \
    OWN->phase = -0x1F400; \
}
void func_8006BE3C(void)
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
    lift = 0xA00;
    g_current_controller->actor = 0;
    CREATE(nearest);
    first = g_current_controller->actor;
    g_current_controller->args[6] = (u32)g_current_controller->next;
    for (i = 0; i < count; i++) {
        int distance;
        g_current_controller->actor = first;
        distance = nearest + random_uniform(farthest - nearest);
        CREATE(distance);
        if ((i + 1) % 5 == 0) {
            controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
            controller_wait(10);
            g_current_controller->actor = 0;
            CREATE(nearest);
            first = g_current_controller->actor;
            g_current_controller->args[6] = (u32)g_current_controller->next;
        }
    }
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
    controller_exit_current();
}
