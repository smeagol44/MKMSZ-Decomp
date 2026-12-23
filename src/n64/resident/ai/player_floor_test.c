#include "actors.h"
#include "inventory.h"


/* A missing player controller reports the same code as a grounded player. */
int player_floor_test(void)
{
    Controller *c = g_player_controller;
    if (!c) return 0x4000;
    if (c->actor->y < c->floor_y) return 0x8000;
    return 0x4000;
}
