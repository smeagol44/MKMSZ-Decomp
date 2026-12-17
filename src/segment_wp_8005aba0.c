#include "actors.h"
extern u16 D_802E8290;
extern u16 D_802E8292;

u16 func_8005ABA0(Actor *actor)
{
    if (actor->tag != 1)
        return D_802E8292;
    return D_802E8290;
}
