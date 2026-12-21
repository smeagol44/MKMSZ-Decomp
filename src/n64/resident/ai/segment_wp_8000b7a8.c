#include "actors.h"

void enemy_count_history_match(u16 value)
{
    if (*(u16 *)g_current_controller->arg0 == value) g_current_controller->args[1]++;
    g_current_controller->arg0 += 2;
}
