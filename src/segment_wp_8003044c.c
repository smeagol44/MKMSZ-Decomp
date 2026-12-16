#include "actors.h"
void func_8003044C(void)
{
    Controller *c = g_current_controller;
    byte *p;
    do {
        p = c->stream;
        c->stream = p + 4;
    } while (*(u32 *)p);
    g_current_controller->stream -= 8;
}
