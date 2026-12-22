#include "actors.h"
extern void actor_flip_facing(byte *actor);
extern void action_begin(Actor *actor);
extern void action_begin_special(Actor *a);
void action_begin_by_mode(u16 mode, u16 action, u16 flip, Actor *actor)
{
    switch (mode) {
    case 0:
        action_begin_special(actor);
        g_current_controller->action = action;
        break;
    case 1:
        g_current_controller->action = action;
        action_begin(actor);
        break;
    case 2:
        action_begin(actor);
        break;
    }
    if (flip == 1)
        actor_flip_facing((byte *)actor);
}
