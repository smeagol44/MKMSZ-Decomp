#include "actors.h"
extern void enemy_end_action(void);
extern void player_somersault_kick(void);
void enemy_land_with_kick_past_player(void)
{
    Actor *a = g_current_controller->actor;
    g_current_controller->arg1 = (struct Pickup *)(a->x >> 8);
    g_current_controller->args[0] = g_player_controller->actor->x >> 8;
    if ((int)a->velocity_x > 0) {
        if ((u32)g_current_controller->arg1 < g_current_controller->args[0]) return;
    } else {
        if (g_current_controller->args[0] < (u32)g_current_controller->arg1) return;
    }
    player_somersault_kick();
    enemy_end_action();
}
