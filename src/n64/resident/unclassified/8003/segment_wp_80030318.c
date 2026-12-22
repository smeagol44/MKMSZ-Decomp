#include "actors.h"
extern byte *animation_select_stream(u16, short);
void animation_seek_secondary_terminator(short index)
{
    Controller *c;
    byte *p;
    animation_select_stream(1, index);
    c = g_current_controller;
    while (p = c->stream, c->stream = p + 4, *(u32 *)p)
        ;
}
