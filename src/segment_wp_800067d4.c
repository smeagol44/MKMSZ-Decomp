#include "actors.h"
extern void enemy_end_action(void);
extern void func_80033CC8(void);
void func_800067D4(void)
{
    Actor *a = g_current_controller->actor;
    g_current_controller->records = (struct Pickup *)(a->x >> 8);
    g_current_controller->args[0] = g_player_controller->actor->x >> 8;
    if ((int)a->field14 > 0) {
        if ((u32)g_current_controller->records < g_current_controller->args[0]) return;
    } else {
        if (g_current_controller->args[0] < (u32)g_current_controller->records) return;
    }
    func_80033CC8();
    enemy_end_action();
}
