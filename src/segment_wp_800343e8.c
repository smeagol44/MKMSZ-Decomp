#include "actors.h"

int func_800343E8(void)
{
    int facing;
    Actor *actor;
    facing = 0;
    actor = g_current_controller->actor;
    if (g_current_controller->field6BC & 1) {
        facing = ((int)player_actor->fieldE0 < (int)actor->fieldE0) << 4;
    } else if (player_actor->x < actor->x) {
        facing = 0x10;
    }
    if ((actor->render & 0x10) == facing) return 0x8000;
    return 0x4000;
}
