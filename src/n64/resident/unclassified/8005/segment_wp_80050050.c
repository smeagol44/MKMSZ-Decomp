#include "actors.h"
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern signed char sfx_pan_from_view(void);
extern void monk_drop_weapon(Actor *);
extern void reaction_preamble(int, int, int, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern int fighter_is_low(void);
extern void animation_play_primary(u16 ticks, short index);
extern void actor_clear_motion(Actor *a);
extern void action_exit(Actor *);
extern int controller_is_player(void);
extern void reaction_air_launch_get_up(void);
extern void reaction_push_corner_after_one_hit(void);
void reaction_high_hit_air_launch(void)
{
    sfx_play_random_kind_sound(0x13, 2, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    monk_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int)reaction_air_launch_get_up, 1, (int)reaction_push_corner_after_one_hit);
    actor_set_velocity_from_opponent(g_current_controller, g_current_controller->actor, 0x48000);
    if ((fighter_is_low() & 0xFFFF) == 0x8000) {
        animation_play_primary(3, 7);
    } else {
        animation_play_primary(3, 0x1D);
    }
    actor_clear_motion(g_current_controller->actor);
    action_exit(g_current_controller->actor);
    if ((controller_is_player() & 0xFFFF) == 0x8000) {
        action_exit(g_current_controller->actor);
    }
}
