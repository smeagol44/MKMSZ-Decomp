#include "actors.h"
extern void actor_clear_motion(Actor *), func_802F5290(u32, u32);

void func_802F3B20(u32 a, u32 b)
{
    u16 action = g_player_controller->action;
    if ((action == 0x1A) | (action == 0x20)) {
        actor_clear_motion(g_current_controller->actor);
        func_802F5290(a, b);
    }
}
