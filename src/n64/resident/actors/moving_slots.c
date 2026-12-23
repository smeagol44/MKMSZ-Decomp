#include "action_calls.h"
#include "moving_record.h"

extern void fire_god_spawn(void);
extern int D_801AE450, D_802ECD7C;

/* The child inherits a texture number in the actor word, plus position and
 * an optional stream tag. It exits before consuming these in the US build. */
static __inline__ void request_slot(u32 index, int i, byte *stream)
{
    g_current_controller->args[6] = (u32)field_80111FF0[index].x << 8;
    g_current_controller->args[7] = D_802ECD7C;
    g_current_controller->actor = (Actor *)(i + 0x21);
    g_current_controller->stream = stream;
    g_current_controller->arg1 = 0;
    g_current_controller->arg0 = 0;
    controller_clone_alloc((u16)(i + 2), fire_god_spawn);
    controller_wait(60);
}

void controller_poll_moving_slots(void)
{
    int i, count, distance;
    Controller *slot;
    register Controller *seed __asm__("$20");
    Controller *victim;
    u32 index = g_current_controller->args[6];
    /* The stock loop never initializes s4 before its first scan. A full
     * scan with no positive distance reuses its incoming or previous value.
     * See docs/campaigns/omega/11/omega11-actors.md for the class-4 reachability limit. */
    __asm__ __volatile__("" : "=r"(seed));
    victim = seed;
    D_801AE450 = 1;
    for (;;) {
        controller_wait(30);
        /* The same word marks the flagged case or tracks the largest
         * signed horizontal distance when all three classes are present. */
        distance = 0;
        if (!g_player_controller)
            continue;
        count = 0;
        for (i = 0; i < 3; i++) {
            slot = controller_find_masked(i + 2, 0xFFFF);
            if (slot) {
                if ((slot->field69C & 0x8000) && (field_80111FF0[index].flags & 0x2000))
                    distance = 1;
                count++;
            }
        }
        if ((count == 3) & !distance) {
            for (i = 0; i < 3; i++) {
                slot = controller_find_masked(i + 2, 0xFFFF);
                if (slot) {
                    int dx = slot->actor->x - (u32)g_player_controller->actor->x;
                    if (dx >= 0 ? dx > distance
                                : (int)((u32)g_player_controller->actor->x - slot->actor->x) > distance) {
                        /* The winning path reloads both coordinates. */
                        __asm__ __volatile__("" ::: "memory");
                        victim = slot;
                        distance = victim->actor->x - (u32)g_player_controller->actor->x;
                        if (distance < 0)
                            distance = (u32)g_player_controller->actor->x - victim->actor->x;
                    }
                }
            }
            actor_list_remove(victim->actor, &active_actors);
            distance = 0;
            controller_remove(victim);
        }
        if (distance) {
            for (i = 0; i < 2; i++) {
                if (!controller_find_masked(i + 2, 0xFFFF)) {
                    request_slot(index, i, 0);
                }
            }
        }
        if (!distance && !(field_80111FF0[index].flags & 0x2000)) {
            for (i = 0; i < 3; i++) {
                if (!controller_find_masked(i + 2, 0xFFFF)) {
                    request_slot(index, i, (byte *)(index | 0x8000));
                    break;
                }
            }
        }
    }
}
