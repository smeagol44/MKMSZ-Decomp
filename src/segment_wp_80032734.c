#include "actors.h"
extern int func_80031DDC(Controller *);
void func_80032734(Controller *c, Actor *a, int v)
{
    if ((u16)func_80031DDC(c) == 0x8000)
        player_set_horizontal_velocity(a, -v);
    else
        player_set_horizontal_velocity(a, v);
}
