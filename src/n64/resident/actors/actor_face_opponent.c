#include "action_calls.h"

extern int controller_opponent_side(Controller *);
extern void actor_flip_facing(byte *);

void actor_face_opponent(Actor *actor)
{
    int desired = 0x10;
    int side = (u16)controller_opponent_side(g_current_controller);
    if (side != 0x5555) {
        if (side == 0x8000) desired = 0;
        else if (!side) return;
        if ((u16)desired != (actor->render & 0x10))
            actor_flip_facing((byte *)actor);
    }
}
