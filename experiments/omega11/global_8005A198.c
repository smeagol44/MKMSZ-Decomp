/* Excluded trial. All eight entries share the ring period. This copies
 * through the allocator result without checking capacity. The saved
 * timestamps have no visible reader in the emitted loop. */
#include "action_calls.h"
extern Actor *actor_alloc(void);
extern int field_802C0CE8;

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
                *trail[i] = *g_player_controller->actor;
                trail[i]->next = 0;
                trail[i]->render |= 0x2000;
                trail[i]->flags |= 0x2000;
                trail[i]->flags &= ~0x10;
                trail[i]->field14 = 0;
                trail[i]->phase = 0;
                trail[i]->layer = 0;
                trail[i]->fieldFC = 128;
                trail[i]->fieldFE = 128;
                trail[i]->field100 = 128;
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
