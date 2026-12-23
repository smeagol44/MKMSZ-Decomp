#include "actors.h"

void wind_decay_player_push(int *v)
{
    Actor *a = g_player_controller->actor;
    if (*v) {
        a->velocity_x = *v;
        if (*v < 0) *v += 0xA000;
        else *v -= 0xA000;
    }
}
