#include "actors.h"
extern byte *func_8002FE54(u16, short);
void func_80030318(short index)
{
    Controller *c;
    byte *p;
    func_8002FE54(1, index);
    c = g_current_controller;
    while (p = c->stream, c->stream = p + 4, *(u32 *)p)
        ;
}
