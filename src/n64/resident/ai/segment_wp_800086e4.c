#include "actors.h"

int func_800086E4(short limit)
{
    Actor *a;
    Controller *c;
    int d;
    c = g_current_controller;
    a = c->field63C;
    if ((int)a->phase < 0) return 0x4000;
    d = c->field640->floor_y - *(short *)&a->y;
    if (limit < d) return 0x4000;
    return 0x8000;
}
