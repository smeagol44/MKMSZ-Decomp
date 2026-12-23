#include "action_calls.h"
#include "restart.h"

extern int *strike_lists_by_kind[];
extern u16 strike_was_blocked;
extern u16 strike_query(int a, u16 b);
extern int actor_left_view(Actor *a, int margin);
extern void quan_chi_flying_effect_leave(void);
extern void quan_chi_flying_effect_hold(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void texture_release(int id);

void quan_chi_flying_effect(void)
{
    Actor *actor = g_current_controller->actor;
    int hit;

    sfx_play_panned(0x1CD, 0, sfx_pan_from_view());
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x60000);
    else
        player_set_horizontal_velocity((byte *)actor, 0x60000);
    animation_rate_init(2);
    do {
        hit = strike_query(strike_lists_by_kind[g_current_controller->actor->kind][0x12], 0);
        if (hit == 0x8000)
            break;
        animation_rate_advance();
        controller_wait(1);
    } while (!actor_left_view(actor, 60));

    if (hit == 0x8000) {
        if (strike_was_blocked == 1) {
            RESUME_WITH_TARGET(quan_chi_flying_effect_leave);
        } else {
            RESUME_WITH_TARGET(quan_chi_flying_effect_hold);
        }
    }
    sfx_stop_descriptor(0x1CD);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->owned_texture);
    controller_exit_current();
}
