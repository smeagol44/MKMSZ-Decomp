#include "actors.h"
void func_800303D8(void)
{
    Controller *c = g_current_controller;
    byte *p;
    do {
        p = c->stream;
        c->stream = p + 4;
    } while (*(u32 *)p);
}
