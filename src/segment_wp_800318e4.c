#include "actors.h"
extern int animation_advance(byte *);

u16 func_800318E4(void)
{
    Controller *saved;
    Controller *partner;
    Controller *cur;
    byte *old;
    byte *s;
    u16 r;
    animation_advance((byte *)g_current_controller->actor);
    saved = g_current_controller;
    partner = saved->field640;
    s = (byte *)saved->args[7];
    old = partner->stream;
    partner->stream = s;
    g_current_controller = partner;
    r = animation_advance((byte *)saved->args[6]);
    cur = g_current_controller;
    s = cur->stream;
    g_current_controller = saved;
    cur->stream = old;
    saved->args[7] = (u32)s;
    return r;
}
