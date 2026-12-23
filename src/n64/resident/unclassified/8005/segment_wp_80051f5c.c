#include "action_calls.h"
extern void animation_play_primary(u16 ticks, short index);
extern void reaction_preamble(int, int, int, int), reaction_light_hit_airborne(void), reaction_limit_streak_6_4(void);
extern int controller_opponent_side(Controller *);
extern void monk_drop_weapon(Actor *), sfx_play_hit_5_or_6(void), blood_start_for_victim(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);

void reaction_light_hit(void)
{
    g_current_controller->hit_streak++;
    sfx_play_hit_5_or_6();
    sfx_play_random_kind_sound(2, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    if (g_current_controller->hit_streak >= 3)
        monk_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int)reaction_light_hit_airborne, 1, (int)reaction_limit_streak_6_4);
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    blood_start_for_victim();
    animation_play_primary(4, 0x1C);
    action_exit(g_current_controller->actor);
}
