#include "actors.h"
int strike_target_is_airborne(void)
{
    Controller *c = g_current_controller;
    if (c->opponent_actor->y < c->opponent->floor_y) return 0x8000;
    return 0x4000;
}
