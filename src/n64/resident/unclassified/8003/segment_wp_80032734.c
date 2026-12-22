#include "actors.h"
extern int controller_opponent_side(Controller *);
void actor_set_velocity_from_opponent(Controller *c, Actor *a, int v)
{
    if ((u16)controller_opponent_side(c) == 0x8000)
        player_set_horizontal_velocity(a, -v);
    else
        player_set_horizontal_velocity(a, v);
}
