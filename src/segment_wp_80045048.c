#include "action_calls.h"
extern void texture_release(int);
extern void sfx_stop_descriptor(int);

void func_80045048(void)
{
    int i;
    Actor *a = g_current_controller->actor;
    if (a->render & 0x10)
        a->field14 = 0x50000;
    else
        a->field14 = -0x50000;
    a->phase = -0x50000;
    for (i = 0; i < 20; i++) {
        animation_advance((byte *)a);
        controller_wait(2);
    }
    sfx_stop_descriptor(0x1CD);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->texture102);
    controller_exit_current();
}
