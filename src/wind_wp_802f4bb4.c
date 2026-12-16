#include "actors.h"

void func_802F4BB4(int *v)
{
    Actor *a = g_player_controller->actor;
    if (*v) {
        a->field14 = *v;
        if (*v < 0) *v += 0xA000;
        else *v -= 0xA000;
    }
}
