#include "actors.h"
extern u16 **field_800AF340[];

void func_8004CE6C(u16 index)
{
    Controller *c = g_current_controller;
    c->input = field_800AF340[c->actor->field78][index];
}
