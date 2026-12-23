#include "effect_spawn.h"
#include "action_calls.h"
extern int random_uniform(int);
extern void texture_release(int);

void fire_god_random_effect(void)
{
    int texture;
    Controller *c = g_current_controller;
    c->arg0 = c->actor->x;
    c->arg1 = (struct Pickup *)c->actor->y;
    c->args[0] = c->actor->z;
    spawn_effect_from_args(12, 16, 20, 50, 58, &texture, 0x57AB4);
    switch (random_uniform(4) - 1) {
    case 0: animation_select_stream(1, 16); break;
    case 1: animation_select_stream(1, 17); break;
    default: animation_select_stream(1, 18); break;
    }
    animation_play_phase(3);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
