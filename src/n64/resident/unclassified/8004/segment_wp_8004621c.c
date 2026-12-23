#include "effect_spawn.h"
#include "action_calls.h"
extern void texture_release(int);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
void enemy_pulse_outward_process(void)
{
    int texture;
    Controller *c;
    spawn_effect_from_actor(g_current_controller->actor->kind, 12, 108, 20, 90, &texture, 0x4EBD0);
    c = g_current_controller;
    if (c->actor->render & 0x10) {
        c->actor->x -= 0x6400;
        player_set_horizontal_velocity((byte *)c->actor, -0x38000);
    } else {
        c->actor->x += 0x6400;
        player_set_horizontal_velocity((byte *)c->actor, 0x38000);
    }
    g_current_controller->actor->y += 0x3700;
    animation_select_stream(1, 12);
    animation_play_phase(3);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
