#include "action_calls.h"
extern int controller_opponent_side(Controller *);

void wind_boss_face_player(void)
{
    Actor *actor = g_current_controller->actor;
    short desired = 0x10;
    int side = (u16)controller_opponent_side(g_current_controller);
    if (side == 0x8000) desired = 0;
    else if (!side) return;
    if ((u16)desired != (actor->render & 0x10)) {
        animation_select_stream(0, 3);
        animation_play_phase(4);
        animation_select_stream(1, 0);
    }
}
