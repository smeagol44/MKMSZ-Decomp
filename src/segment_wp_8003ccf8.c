#include "actors.h"
extern Actor *actor_802E83DC;
extern u16 func_8003CD50(void);
int func_8003CCF8(Actor *a, u16 m1, u16 m2)
{
    u16 mask = m1;
    if (a == actor_802E83DC)
        mask = m2;
    if (~mask & func_8003CD50())
        return 2;
    return 1;
}
