#include "actors.h"
int func_8000A3B4(void) {
    Controller *c = g_current_controller;
    if (c->opponent->floor_y - *(short *)&c->opponent_actor->y >= 0x3D) return 0x4000;
    return 0x8000;
}
