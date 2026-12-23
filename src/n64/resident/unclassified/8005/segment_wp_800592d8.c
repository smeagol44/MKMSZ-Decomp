#include "action_calls.h"
extern void reaction_preamble(int, int, int, int), actor_set_velocity_from_opponent(Controller *, Actor *, int),
    animation_play_primary(u16, short), reaction_limit_streak_6_4(void), blood_start_for_victim(void);
extern int controller_opponent_side(Controller *);
extern void action_exit(Actor *);
void shinnok_light_hit(void)
{
    Actor *actor = g_current_controller->actor;
    reaction_preamble(0, 0, 0, (int)reaction_limit_streak_6_4);
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    blood_start_for_victim();
    actor_set_velocity_from_opponent(g_current_controller, actor, 0x1CCCC);
    animation_play_primary(4, 0x1C);
    action_exit(actor);
}
