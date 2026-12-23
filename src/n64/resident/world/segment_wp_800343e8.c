#include "actors.h"

int actor_faces_player(void)
{
    int facing;
    Actor *actor;
    facing = 0;
    actor = g_current_controller->actor;
    if (g_current_controller->trait_flags & 1) {
        facing = ((int)player_actor->path_position < (int)actor->path_position) << 4;
    } else if (player_actor->x < actor->x) {
        facing = 0x10;
    }
    if ((actor->render & 0x10) == facing) return 0x8000;
    return 0x4000;
}
