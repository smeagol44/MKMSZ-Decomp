#include "actors.h"
extern void texture_release(int);
extern Controller *controller_clone_alloc(int, Process);
extern void controller_exit_current(void);
extern void actor_clear_motion(Actor *);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern void model_launch_purple_quads(void);
extern u16 strike_was_blocked;
extern int effect_spawn_x;
extern int effect_spawn_y;
extern int effect_spawn_z;

void shinnok_thrown_effect_impact(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c;
    if (strike_was_blocked == 1)
        gameplay_sfx_wrapper(0x1ca, 0, sfx_pan_from_view());
    else
        gameplay_sfx_wrapper(0x1cb, 0, sfx_pan_from_view());
    actor_clear_motion(a);
    animation_select_stream(1, 6);
    if (a->render & 0x10)
        a->x = g_player_controller->actor->x + 0x1e00;
    else
        a->x = g_player_controller->actor->x - 0x1e00;
    effect_spawn_x = a->x;
    effect_spawn_y = a->y - 0x10000;
    effect_spawn_z = a->z;
    c = controller_clone_alloc(0x100, model_launch_purple_quads);
    c->arg0 = effect_spawn_x;
    c->arg1 = (struct Pickup *)effect_spawn_y;
    c->args[0] = effect_spawn_z;
    animation_play_phase(2);
    texture_release(a->owned_texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
