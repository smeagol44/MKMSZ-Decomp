#include "actors.h"
int actor_faces_actor(Actor *a, Actor *b)
{
    int facing = 0;
    if (a->path_id && b->path_id)
        facing = ((int)a->path_position > (int)b->path_position) << 4;
    else if (a->x > b->x)
        facing = 0x10;
    if ((a->render & 0x10) == facing)
        return 0x8000;
    return 0x4000;
}
