#include "actors.h"

extern int controller_opponent_side(Controller *);
extern int strike_query(int id, int mode);
extern int *strike_lists_by_kind[];

int decision_test_player_approaching(void)
{
    int v = *(int *)((byte *)g_player_controller->actor + 0x58);
    if (v == 0) return 0x4000;
    if (v > 0) {
        if (controller_opponent_side(g_current_controller) == 0x8000) return 0x4000;
        return 0x8000;
    }
    if (controller_opponent_side(g_current_controller) == 0x8000) return 0x8000;
    return 0x4000;
}

int decision_query_player_strike(void)
{
    Controller *saved = g_current_controller;
    Actor *actor = saved->actor;
    int result;
    g_current_controller = g_player_controller;
    result = (u16)strike_query(strike_lists_by_kind[g_player_controller->actor->kind][(u16)g_player_controller->strike_index], 1);
    g_current_controller = saved;
    saved->actor = actor;
    return result;
}
