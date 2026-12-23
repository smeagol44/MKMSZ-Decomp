#include "actors.h"

int decision_test_player_height(short limit)
{
    Actor *a;
    Controller *c;
    int d;
    c = g_current_controller;
    a = c->opponent_actor;
    if ((int)a->velocity_y < 0) return 0x4000;
    d = c->opponent->floor_y - *(short *)&a->y;
    if (limit < d) return 0x4000;
    return 0x8000;
}
