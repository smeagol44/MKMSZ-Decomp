#include "action_calls.h"
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void reaction_preamble(int, int, int, int);
extern void camera_shake_one_tick(void);
extern int controller_opponent_side(Controller *);
extern Controller *g_player_controller;
void pad_schedule_pulses(short priority, short b, short c, short d, u16 e, u16 f, u16 g, u16 h);

void reaction_straight_up_launch(void)
{
    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    camera_shake_one_tick();
    if (g_current_controller == g_player_controller) {
        pad_schedule_pulses(0x19, 0x3C, 0xF, 3, 0, 6, 5, 6);
    }
    reaction_preamble(0, 0, 4, 0);
    g_current_controller->stream = controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = (u32) g_current_controller->actor->x;
    g_current_controller->args[7] = (u32) g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, -0xF0A3D, 0x8EE1, 3, 0x31);
    camera_shake_one_tick();
    fighter_land_hard();
}
