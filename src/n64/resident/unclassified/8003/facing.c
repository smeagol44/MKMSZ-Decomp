#include "action_calls.h"
extern int func_80031DDC(Controller *);
extern void actor_flip_facing(byte *);

void func_80031EF0(Actor *actor)
{
    int desired = 0x10;
    int side = (u16)func_80031DDC(g_current_controller);
    if (side != 0x5555) {
        if (side == 0x8000) desired = 0;
        else if (!side) return;
        if ((u16)desired != (actor->render & 0x10))
            actor_flip_facing((byte *)actor);
    }
}
