#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern void animation_play_primary(u16, short);
void reaction_double_push(void)
{
    Actor *actor = g_current_controller->actor;
    sfx_play_random_kind_sound(4, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 1, 0);
    if (g_current_controller->opponent_actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x2B333);
    else
        player_set_horizontal_velocity((byte *)actor, 0x2B333);
    animation_play_primary(4, 0x1D);
    if (g_current_controller->opponent_actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x1CCCC);
    else
        player_set_horizontal_velocity((byte *)actor, 0x1CCCC);
    animation_play_primary(6, 0x20);
    action_exit(g_current_controller->actor);
}
