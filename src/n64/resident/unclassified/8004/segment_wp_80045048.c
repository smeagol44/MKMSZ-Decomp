#include "action_calls.h"
extern void texture_release(int);
extern void sfx_stop_descriptor(int);

void quan_chi_flying_effect_leave(void)
{
    int i;
    Actor *a = g_current_controller->actor;
    if (a->render & 0x10)
        a->velocity_x = 0x50000;
    else
        a->velocity_x = -0x50000;
    a->velocity_y = -0x50000;
    for (i = 0; i < 20; i++) {
        animation_advance((byte *)a);
        controller_wait(2);
    }
    sfx_stop_descriptor(0x1CD);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->owned_texture);
    controller_exit_current();
}
