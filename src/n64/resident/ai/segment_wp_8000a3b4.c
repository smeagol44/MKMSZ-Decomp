#include "actors.h"
int decision_test_player_low_61(void) {
    Controller *c = g_current_controller;
    if (c->opponent->floor_y - *(short *)&c->opponent_actor->y >= 0x3D) return 0x4000;
    return 0x8000;
}
