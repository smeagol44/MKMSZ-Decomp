#include "actors.h"
int func_8004DB90(void)
{
    Controller *c = g_current_controller;
    if (c->field63C->y < c->field640->floor_y) return 0x8000;
    return 0x4000;
}
