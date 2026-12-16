#include "actors.h"
extern void func_80031B00(int, int, u16);

int func_800317C8(Actor *actor)
{
    Controller *c = g_current_controller;
    byte *p = c->stream;
    u16 render = actor->render;
    u32 v;
    c->stream = p + 4;
    v = *(u32 *)p;
    if (v == 13) {
        c->stream = p + 8;
        v = *(u32 *)(p + 4);
    }
    if (v >= 16) {
        func_80031B00(1, (int)(actor->base + v), render);
        v = *(u32 *)g_current_controller->stream;
        if (v >= 16)
            return 0x4000;
    }
    if (v == 0)
        return 0x8000;
    if (v == 1)
        g_current_controller->stream = actor->base + *(u32 *)(g_current_controller->stream + 4);
    return 0x4000;
}
