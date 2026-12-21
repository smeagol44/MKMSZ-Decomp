#include "actors.h"
extern int func_80031DDC(Controller *);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
void func_80031CA8(Controller *c, byte *actor, int v)
{
    if ((u16)func_80031DDC(c) == 0x4000)
        player_set_horizontal_velocity(actor, -v);
    else
        player_set_horizontal_velocity(actor, v);
}
