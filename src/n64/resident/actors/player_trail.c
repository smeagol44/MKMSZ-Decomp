/* Fading copies of the player actor. All eight entries share the ring
 * period. actor_alloc is not checked, so a copy can target guest address
 * zero and is then requested again on the next pass. The timestamps have
 * no reader. See docs/campaigns/omega/15/omega15-shared.md. */
#include "action_calls.h"
#include "target_access.h"
extern Actor *actor_alloc(void);
extern int field_802C0CE8;

#define GHOST TARGET_RECORD(Actor, trail[i])

void func_8005A198(void)
{
    Actor *trail[8];
    int saved[8];
    int i, j;
    u32 ticks = 0;
    for (i = 7; i >= 0; i--)
        trail[i] = 0;
    do {
        for (i = 0; i < 8; i++) {
            if (!trail[i]) {
                trail[i] = actor_alloc();
                *GHOST = *g_player_controller->actor;
                GHOST->next = 0;
                GHOST->render |= 0x2000;
                GHOST->flags |= 0x2000;
                GHOST->flags &= ~0x10;
                GHOST->field14 = 0;
                GHOST->phase = 0;
                GHOST->layer = 0;
                GHOST->fieldFC = 128;
                GHOST->fieldFE = 128;
                GHOST->field100 = 128;
                saved[i] = field_802C0CE8;
                actor_list_insert(trail[i], &active_actors);
            }
            for (j = 0; j < 8; j++)
                if (trail[j]) {
                    trail[j]->fieldFC -= 20;
                    trail[j]->fieldFE -= 20;
                    trail[j]->field100 -= 20;
                    if (trail[j]->fieldFC < 0) {
                        actor_list_remove(trail[j], &active_actors);
                        trail[j] = 0;
                    }
                }
            ticks++;
            controller_wait(1);
        }
    } while (ticks < (u32)g_current_controller->arg0);
    for (i = 0; i < 8; i++)
        if (trail[i]) actor_list_remove(trail[i], &active_actors);
    controller_exit_current();
}
