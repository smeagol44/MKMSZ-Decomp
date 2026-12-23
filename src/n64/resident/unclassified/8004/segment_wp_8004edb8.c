#include "action_calls.h"
extern void animation_play_primary(u16, short), reaction_preamble(int, int, int, int);
extern void sfx_play_hit_39_or_40(void);
extern void hit_blood_start(void), spawn_knockdown_dust(void);
extern void player_set_horizontal_velocity(byte *, u32);
extern int earth_boss_active;

void reaction_moving_model_hit(void)
{
    Actor *actor = g_current_controller->actor;
    reaction_preamble(2, 0, 0, 0);
    gameplay_sfx_wrapper(0x14, 0, sfx_pan_from_view());
    sfx_play_hit_39_or_40();
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x39999);
    else
        player_set_horizontal_velocity((byte *)actor, -0x39999);
    g_current_controller->stream = (byte *)g_current_controller->actor->velocity_x;
    g_current_controller->args[6] = actor->x;
    g_current_controller->args[7] = actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    if (g_current_controller->airborne_ticks) {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 13, -0xB47AE, 0x8EE1, 4, 30);
        if (earth_boss_active)
            controller_clone_alloc(0x15, spawn_knockdown_dust);
        fighter_land_hard();
        return;
    }
    animation_play_primary(6, 32);
    action_exit(actor);
}
