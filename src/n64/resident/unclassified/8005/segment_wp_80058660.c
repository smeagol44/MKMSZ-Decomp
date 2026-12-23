#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern void fighter_land_hard(void), camera_shake_one_tick(void);
void reaction_launch_attacker_way(void)
{
    Actor *actor = g_current_controller->actor;
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    camera_shake_one_tick();
    reaction_preamble(0, (int)reaction_airborne_knockdown, 1, 0);
    if (g_current_controller->opponent_actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x48000);
    else
        player_set_horizontal_velocity((byte *)actor, 0x48000);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 13, -0x4B333, 0x6947, 5, 30);
    camera_shake_one_tick();
    fighter_land_hard();
}
