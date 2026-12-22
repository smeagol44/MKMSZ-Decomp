#include "action_calls.h"

int player_faces_current(void)
{
    u16 side = (player_actor->x < g_current_controller->actor->x) << 4;
    if ((player_actor->render & 0x10) == side)
        return 0x4000;
    return 0x8000;
}
