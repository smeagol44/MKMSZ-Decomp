#include "actors.h"
extern void func_80061220(int y);
extern int D_802909E8;
extern int D_802C0FF4;
extern int D_800C244C;
extern int D_802E8224;

void func_802EDC34(void)
{
    Controller *c = g_current_controller;
    int y;

    c->arg0 = c->actor->x;
    y = c->actor->y;
    D_802909E8 = 0;
    D_802C0FF4 = -0x18;
    D_800C244C = 15;
    D_802E8224 = 10;
    c->args[4] = 0xFF;
    c->args[0] = 0;
    c->args[2] = 0;
    c->args[3] = 0;
    y -= 0x8000;
    *(int *)&c->records = y;
    func_80061220(y);
}
