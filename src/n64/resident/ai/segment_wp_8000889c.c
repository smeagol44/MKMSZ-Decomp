#include "actors.h"
extern int func_8002BA04(int id, int mode);
extern int *field_800AF340[];
int decision_query_player_strike(void)
{
    Controller *saved = g_current_controller;
    Actor *actor = saved->actor;
    int result;
    g_current_controller = g_player_controller;
    result = (u16)func_8002BA04(field_800AF340[g_player_controller->actor->field78][(u16)g_player_controller->field6C2], 1);
    g_current_controller = saved;
    saved->actor = actor;
    return result;
}
