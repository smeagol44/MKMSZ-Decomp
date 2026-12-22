#include "actors.h"
int strike_target_is_airborne(void)
{
    Controller *c = g_current_controller;
    if (c->field63C->y < c->field640->floor_y) return 0x8000;
    return 0x4000;
}
