#include "actors.h"
extern void actor_flip_facing(byte *actor);
void func_80031F70(Actor *actor, int x)
{
    int desired;
    if (x == actor->x)
        return;
    desired = 0;
    if (actor->x >= x)
        desired = 0x10;
    if (desired != (actor->render & 0x10))
        actor_flip_facing((byte *)actor);
}
