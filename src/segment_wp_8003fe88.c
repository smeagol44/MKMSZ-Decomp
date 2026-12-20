#include "action_calls.h"
extern void func_80046F74(int, int, int, int, int, int *, int);
extern int func_80015F80(int);
extern void texture_release(int);

void func_8003FE88(void)
{
    int texture;
    Controller *c = g_current_controller;
    c->arg0 = c->actor->x;
    c->records = (struct Pickup *)c->actor->y;
    c->args[0] = c->actor->z;
    func_80046F74(12, 16, 20, 50, 58, &texture, 0x57AB4);
    switch (func_80015F80(4) - 1) {
    case 0: animation_select_stream(1, 16); break;
    case 1: animation_select_stream(1, 17); break;
    default: animation_select_stream(1, 18); break;
    }
    animation_play_phase(3);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
