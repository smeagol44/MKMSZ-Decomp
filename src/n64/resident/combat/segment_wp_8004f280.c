#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern void sfx_play_hit_39_or_40(void);
extern void hit_blood_start(void), spawn_knockdown_dust(void);
extern void player_set_horizontal_velocity(byte *, u32);
extern int earth_boss_active;
extern int stage_id;
extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);

void reaction_hazard_high_launch(void)
{
    Actor *actor = g_current_controller->actor;
    reaction_preamble(2, 0, 0, 0);
    if (stage_id != 8) {
        gameplay_sfx_wrapper(0xB9, 0, sfx_pan_from_view());
        gameplay_sfx_wrapper(0xA8, 0, sfx_pan_from_view());
    }
    sfx_play_hit_39_or_40();
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x56666);
    else
        player_set_horizontal_velocity((byte *)actor, -0x56666);
    if (stage_id == 8) {
        g_current_controller->args[2] = actor->z;
        g_current_controller->args[3] = 15;
        g_current_controller->arg0 = actor_left_fixed(actor);
        g_current_controller->arg1 = (struct Pickup *)actor_right_fixed(actor);
        g_current_controller->args[0] = actor_top_fixed(actor);
        g_current_controller->args[1] = actor_bottom_fixed(actor);
        controller_clone_alloc(0x15, spawn_contact_burst);
    } else {
        g_current_controller->stream = (byte *)g_current_controller->actor->velocity_x;
        g_current_controller->args[6] = actor->x;
        g_current_controller->args[7] = actor->y;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, hit_blood_start);
    }
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 13, -0xB47AE, 0x8EE1, 4, 30);
    if (earth_boss_active)
        controller_clone_alloc(0x15, spawn_knockdown_dust);
    fighter_land_hard();
}
