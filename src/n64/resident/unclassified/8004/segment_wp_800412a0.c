#include "action_calls.h"
extern int actor_outside_padded_view(Actor *a);
extern void func_80041094(void);

void func_800412A0(void)
{
    Actor *a = g_current_controller->actor;
    if (actor_outside_padded_view(a)) {
        *(int *)((byte *)a + 0x2C) += (a->x < g_player_controller->actor->x) ? 0x2BC00 : -0x2BC00;
        g_current_controller->field68C = (Controller *)func_80041094;
    }
}
