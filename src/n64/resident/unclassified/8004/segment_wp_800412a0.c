#include "action_calls.h"
extern int actor_outside_padded_view(Actor *a);
extern void enemy_teleport_dive_contact(void);

void enemy_teleport_dive_tick(void)
{
    Actor *a = g_current_controller->actor;
    if (actor_outside_padded_view(a)) {
        *(int *)((byte *)a + 0x2C) += (a->x < g_player_controller->actor->x) ? 0x2BC00 : -0x2BC00;
        g_current_controller->field68C = (Controller *)enemy_teleport_dive_contact;
    }
}
