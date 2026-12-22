#include "actors.h"
extern int controller_opponent_side(Controller *);
int func_80031EBC(Controller *c)
{
    if ((u16)controller_opponent_side(c) == 0x8000) return 0x4000;
    return 0x8000;
}
