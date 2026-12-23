#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void animation_play_primary(u16 ticks, short index);
void reaction_moving_object_push(void)
{
    Actor *a = g_current_controller->actor;
    reaction_preamble(2, 0, 0, 0);
    if (a->render & 0x10)
        player_set_horizontal_velocity((byte *)a, 0x4F333);
    else
        player_set_horizontal_velocity((byte *)a, -0x4F333);
    animation_play_primary(6, 32);
    action_exit(a);
}
