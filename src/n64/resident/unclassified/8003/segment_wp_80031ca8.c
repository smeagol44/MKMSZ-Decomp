#include "actors.h"
extern int controller_opponent_side(Controller *);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
void actor_set_velocity_toward_opponent(Controller *c, byte *actor, int v)
{
    if ((u16)controller_opponent_side(c) == 0x4000)
        player_set_horizontal_velocity(actor, -v);
    else
        player_set_horizontal_velocity(actor, v);
}
