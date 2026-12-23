#include "action_calls.h"
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void reaction_preamble(int, int, int, int);
extern void camera_shake_one_tick(void);
extern int controller_opponent_side(Controller *);

void reaction_shaking_high_rise(void)
{
    Actor *temp_v1;

    sfx_play_random_sound(0xF4, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    camera_shake_one_tick();
    reaction_preamble(0, 0, 4, 0);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x800;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x1CCCC, -0x10EB85, 0x8EE1, 4, 0x1E);
    fighter_land_hard();
}
