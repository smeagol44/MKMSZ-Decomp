#include "action_calls.h"
extern void reaction_preamble(int, int, int, int), actor_set_velocity_from_opponent(Controller *, Actor *, int),
    animation_play_primary(u16, short);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void monk_drop_weapon(Actor *), reaction_push_corner_after_one_hit(void), reaction_air_knockdown_corner(void);
extern int fighter_is_low(void), controller_is_player(void);
extern void actor_clear_motion(Actor *), action_exit(Actor *);
void reaction_long_high_hit_airborne(void)
{
    sfx_play_random_sound(3, 2, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    monk_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int)reaction_air_knockdown_corner, 1, (int)reaction_push_corner_after_one_hit);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x39999);
    if ((u16)fighter_is_low() == 0x4000)
        animation_play_primary(3, 0x1D);
    else
        animation_play_primary(3, 7);
    actor_clear_motion(g_current_controller->actor);
    action_exit(g_current_controller->actor);
    if ((u16)controller_is_player() == 0x8000)
        action_exit(g_current_controller->actor);
}
