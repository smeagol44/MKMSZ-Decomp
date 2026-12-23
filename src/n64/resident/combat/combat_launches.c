#include "action_calls.h"
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int), reaction_light_hit_airborne(void), reaction_limit_streak_6_4(void);
extern void reaction_preamble(int, int, int, int), hit_blood_start(void);
extern void sfx_play_hit_11_or_12(void), sfx_play_hit_39_or_40(void);
extern int controller_opponent_side(Controller *);
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Two launches that differ only in the initial speed. The speed decays by
 * one sixteenth of its magnitude for four ticks. */
void reaction_decaying_push(void)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->hit_streak++;
    reaction_preamble(0, (int)reaction_light_hit_airborne, 1, (int)reaction_limit_streak_6_4);
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 0x32 : 0x33, 0, sfx_pan_from_view());
    if (g_current_controller != g_player_controller)
        sfx_play_hit_11_or_12();
    else
        sfx_play_hit_39_or_40();
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 1, 0);
    g_current_controller->action = 0;
    actor_set_velocity_from_opponent(g_current_controller, actor, 0x48000);
    animation_select_stream(0, 0x1C);
    animation_advance((byte *)actor);
    controller_wait(2);
    animation_advance((byte *)actor);
    controller_wait(4);
    g_current_controller->args[6] = 4;
    do {
        controller_wait(1);
        {
            int speed = actor->velocity_x;
            actor_set_velocity_from_opponent(g_current_controller, actor,
                          ABS(speed) - (ABS((int)actor->velocity_x) >> 4));
        }
    } while (--g_current_controller->args[6]);
    actor_clear_motion(actor);
    g_current_controller->action = 0;
    animation_select_stream(0, 0x1C);
    g_current_controller->stream += 4;
    animation_play_phase(4);
    action_exit(actor);
}

void reaction_decaying_long_push(void)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->hit_streak++;
    reaction_preamble(0, (int)reaction_light_hit_airborne, 1, (int)reaction_limit_streak_6_4);
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 0x32 : 0x33, 0, sfx_pan_from_view());
    if (g_current_controller != g_player_controller)
        sfx_play_hit_11_or_12();
    else
        sfx_play_hit_39_or_40();
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 1, 0);
    g_current_controller->action = 0;
    actor_set_velocity_from_opponent(g_current_controller, actor, 0xACCCC);
    animation_select_stream(0, 0x1C);
    animation_advance((byte *)actor);
    controller_wait(2);
    animation_advance((byte *)actor);
    controller_wait(4);
    g_current_controller->args[6] = 4;
    do {
        controller_wait(1);
        {
            int speed = actor->velocity_x;
            actor_set_velocity_from_opponent(g_current_controller, actor,
                          ABS(speed) - (ABS((int)actor->velocity_x) >> 4));
        }
    } while (--g_current_controller->args[6]);
    actor_clear_motion(actor);
    g_current_controller->action = 0;
    animation_select_stream(0, 0x1C);
    g_current_controller->stream += 4;
    animation_play_phase(4);
    action_exit(actor);
}
