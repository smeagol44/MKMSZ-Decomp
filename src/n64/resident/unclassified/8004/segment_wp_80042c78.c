#include "action_calls.h"
extern void texture_release(int);
extern void model_launch_dark_blue_quads(void);
extern int field_80111DB8;
extern int field_802E7E08;
extern int D_802C0FA4;

void assassin_3_thrown_effect_impact(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c;
    if (a->render & 0x10)
        a->x = g_player_controller->actor->x + 0x1E00;
    else
        a->x = g_player_controller->actor->x - 0x1E00;
    field_80111DB8 = g_current_controller->actor->x;
    field_802E7E08 = g_current_controller->actor->y - 0xD000;
    D_802C0FA4 = g_current_controller->actor->z;
    c = controller_clone_alloc(0x100, model_launch_dark_blue_quads);
    c->arg0 = field_80111DB8;
    c->arg1 = (struct Pickup *)field_802E7E08;
    c->args[0] = D_802C0FA4;
    gameplay_sfx_wrapper(0x1AF, 0, sfx_pan_from_view());
    animation_select_second_phase(0x42);
    animation_play_phase(2);
    texture_release(g_current_controller->actor->owned_texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
