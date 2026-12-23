#include "actors.h"
extern void enemy_count_history_match(u16 value);
extern void enemy_store_opponent_history(Actor *);
int enemy_count_repeated_action(u16 value)
{
    enemy_store_opponent_history(g_current_controller->actor);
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
