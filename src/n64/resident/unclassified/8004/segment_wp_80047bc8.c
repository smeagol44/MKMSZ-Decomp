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
extern u16 field_802ECD88;
extern int field_80111DB8;
extern int field_802E7E08;
extern int D_802C0FA4;

void shinnok_thrown_effect_impact(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c;
    if (field_802ECD88 == 1)
        gameplay_sfx_wrapper(0x1ca, 0, sfx_pan_from_view());
    else
        gameplay_sfx_wrapper(0x1cb, 0, sfx_pan_from_view());
    actor_clear_motion(a);
    animation_select_stream(1, 6);
    if (a->render & 0x10)
        a->x = g_player_controller->actor->x + 0x1e00;
    else
        a->x = g_player_controller->actor->x - 0x1e00;
    field_80111DB8 = a->x;
    field_802E7E08 = a->y - 0x10000;
    D_802C0FA4 = a->z;
    c = controller_clone_alloc(0x100, model_launch_purple_quads);
    c->arg0 = field_80111DB8;
    c->arg1 = (struct Pickup *)field_802E7E08;
    c->args[0] = D_802C0FA4;
    animation_play_phase(2);
    texture_release(a->owned_texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
