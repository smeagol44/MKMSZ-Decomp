#include "action_calls.h"
extern void sfx_play_random_sound(int, int, int, signed char);
extern void texture_release(int);
extern void model_launch_green_quads(void);
extern int effect_spawn_x;
extern int effect_spawn_y;
extern int effect_spawn_z;
void quan_chi_thrown_effect_impact(void)
{
    Actor *a;
    Controller *c;
    actor_clear_motion(g_current_controller->actor);
    a = g_current_controller->actor;
    if (a->render & 0x10)
        a->x = g_player_controller->actor->x + 0x1E00;
    else
        a->x = g_player_controller->actor->x - 0x1E00;
    g_current_controller->actor->y += 0x1E00;
    sfx_play_random_sound(0x1C4, 4, 0, sfx_pan_from_view());
    effect_spawn_x = g_current_controller->actor->x;
    effect_spawn_y = g_current_controller->actor->y - 0xE000;
    effect_spawn_z = g_current_controller->actor->z;
    c = controller_clone_alloc(0x100, model_launch_green_quads);
    c->arg0 = effect_spawn_x;
    c->arg1 = (struct Pickup *)effect_spawn_y;
    c->args[0] = effect_spawn_z;
    animation_select_stream(1, 13);
    animation_play_phase(2);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->owned_texture);
    controller_exit_current();
}
