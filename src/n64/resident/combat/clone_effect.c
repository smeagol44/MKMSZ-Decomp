#include "action_calls.h"
#include "effect_spawn.h"
extern int random_uniform(int);
extern void player_set_horizontal_velocity(byte *, u32), texture_release(int);

void run_scattered_particle(void)
{
    int texture;
    spawn_effect_from_args(12, 16, 60, 50, 58, &texture, 0x57AB4);
    switch (random_uniform(4) - 1) {
    case 0: animation_select_stream(1, 16); break;
    case 1: animation_select_stream(1, 17); break;
    default: animation_select_stream(1, 18); break;
    }
    if ((u32)random_uniform(1000) < 500)
        player_set_horizontal_velocity((byte *)g_current_controller->actor, random_uniform(0x1C000));
    else
        player_set_horizontal_velocity((byte *)g_current_controller->actor, 0u - random_uniform(0x1C000));
    g_current_controller->actor->velocity_y = 0xFFFF0000u - random_uniform(0x30000);
    animation_play_phase(4);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

/* The controller reference survives every wait. The count is reloaded. */
void emit_particles_at_owner(void)
{
    Controller *owner = g_current_controller->field684;
    u32 i;
    for (i = 0; i < g_current_controller->field680; i++) {
        Controller *child = controller_clone_alloc(0x28, run_scattered_particle);
        child->arg0 = owner->actor->x;
        child->arg1 = (struct Pickup *)owner->actor->y;
        child->args[0] = owner->actor->z;
        controller_wait(9);
    }
    controller_exit_current();
}
