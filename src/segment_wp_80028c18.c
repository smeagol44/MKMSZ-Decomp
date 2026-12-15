#include "actors.h"
extern void gameplay_sfx_wrapper(int, int, int);
void func_80028C18(void)
{
    Controller *c = g_current_controller;
    byte *stream = c->stream;
    c->stream += 4;
    gameplay_sfx_wrapper(*(int *)stream, 0, (c->actor->render & 0x10) ? 0 : 0x7F);
}
