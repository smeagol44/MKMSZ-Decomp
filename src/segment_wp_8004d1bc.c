#include "actors.h"
extern void actor_flip_facing(byte *actor);
extern void func_80032880(Actor *actor);
extern void func_80049F90(Actor *a);
void func_8004D1BC(u16 mode, u16 action, u16 flip, Actor *actor)
{
    switch (mode) {
    case 0:
        func_80049F90(actor);
        g_current_controller->action = action;
        break;
    case 1:
        g_current_controller->action = action;
        func_80032880(actor);
        break;
    case 2:
        func_80032880(actor);
        break;
    }
    if (flip == 1)
        actor_flip_facing((byte *)actor);
}
