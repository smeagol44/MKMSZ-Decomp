#include "actors.h"
int func_8000A3B4(void) {
    Controller *c = g_current_controller;
    if (c->field640->floor_y - *(short *)&c->field63C->y >= 0x3D) return 0x4000;
    return 0x8000;
}
