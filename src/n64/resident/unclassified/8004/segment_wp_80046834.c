#include "actors.h"
#include "restart.h"
extern void texture_release(int id);
extern void actor_list_remove(Actor *a, Actor **head);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern int strike_query(int, int);
extern void animation_rate_init(u16 period);
extern void animation_rate_advance(void);
extern int actor_left_view(Actor *, int);
extern byte *strike_lists_by_kind[];
extern void quan_chi_thrown_effect_impact(void);

void quan_chi_thrown_effect_flight(void)
{
    u16 r;
    player_set_horizontal_velocity((byte *)g_current_controller->actor,
                                   (g_current_controller->actor->render & 0x10) ? -0x70000 : 0x70000);
    animation_rate_init(2);
    do {
        animation_rate_advance();
        controller_wait(1);
        r = strike_query(*(int *)(strike_lists_by_kind[g_current_controller->actor->kind] + 0x68), 0);
        if (r == 0x8000) break;
    } while (!actor_left_view(g_current_controller->actor, 0x50));
    if (r == 0x8000) {
        RESUME(quan_chi_thrown_effect_impact)
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->owned_texture);
    controller_exit_current();
}
