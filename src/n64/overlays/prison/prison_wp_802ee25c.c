#include "action_calls.h"

void prison_loop_actor_animation(void)
{
    for (;;) {
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(((u16 *)&g_current_controller->arg0)[1]);
    }
}
