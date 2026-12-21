#include "actors.h"
extern void enemy_count_history_match(u16 value);
extern void func_80055F7C(Actor *);
int enemy_count_repeated_action(u16 value)
{
    func_80055F7C(g_current_controller->actor);
    g_current_controller->args[1] = 0;
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    if (!g_current_controller->args[1]) return 2;
    return 1;
}
