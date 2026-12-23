#include "actors.h"
void wind_boss_place_held_player(int dx, int dy) {
    Actor *a = g_current_controller->actor;
    if (a->render & 0x10)
        g_player_controller->actor->x = a->x - (dx << 8);
    else
        g_player_controller->actor->x = a->x + (dx << 8);
    g_player_controller->actor->y = a->y + (dy << 8);
}
