/* Fading copies of the player actor. All eight entries share the ring
 * period. actor_alloc is not checked, so a copy can target guest address
 * zero and is then requested again on the next pass. The timestamps have
 * no reader. See docs/campaigns/omega/15/omega15-shared.md. */
#include "action_calls.h"
#include "target_access.h"
extern Actor *actor_alloc(void);
extern int field_802C0CE8;

#define GHOST TARGET_RECORD(Actor, trail[i])

void player_afterimages(void)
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
                GHOST->velocity_x = 0;
                GHOST->velocity_y = 0;
                GHOST->layer = 0;
                GHOST->red_scale = 128;
                GHOST->green_scale = 128;
                GHOST->blue_scale = 128;
                saved[i] = field_802C0CE8;
                actor_list_insert(trail[i], &active_actors);
            }
            for (j = 0; j < 8; j++)
                if (trail[j]) {
                    trail[j]->red_scale -= 20;
                    trail[j]->green_scale -= 20;
                    trail[j]->blue_scale -= 20;
                    if (trail[j]->red_scale < 0) {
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
