#include "action_calls.h"
extern void sfx_play_random_sound(int, int, int, signed char);
extern void texture_release(int);
extern void model_launch_green_quads(void);
extern int field_80111DB8;
extern int field_802E7E08;
extern int D_802C0FA4;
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
    field_80111DB8 = g_current_controller->actor->x;
    field_802E7E08 = g_current_controller->actor->y - 0xE000;
    D_802C0FA4 = g_current_controller->actor->z;
    c = controller_clone_alloc(0x100, model_launch_green_quads);
    c->arg0 = field_80111DB8;
    c->arg1 = (struct Pickup *)field_802E7E08;
    c->args[0] = D_802C0FA4;
    animation_select_stream(1, 13);
    animation_play_phase(2);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->owned_texture);
    controller_exit_current();
}
