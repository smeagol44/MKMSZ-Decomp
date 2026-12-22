#include "actors.h"
extern void actor_flip_facing(byte *actor);
void actor_face_x(Actor *actor, int x)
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
