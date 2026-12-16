#include "actors.h"
extern void func_8003196C(Bounds *, u16);

void func_80031B00(u16 mode, Bounds *bounds, u16 render)
{
    Actor *actor;
    u32 saved4, saved5;
    u32 x, y;
    Bounds *old;
    u16 old_render;

    actor = g_current_controller->actor;
    saved5 = g_current_controller->args[5];
    old = actor->bounds;
    saved4 = g_current_controller->args[4];
    old_render = actor->render;
    if (((mode == 1) & (old == bounds)) && render == old_render) {
        return;
    }
    func_8003196C(old, old_render);
    x = g_current_controller->args[4];
    y = g_current_controller->args[5];
    actor->dimensions = bounds->size.packed;
    *(byte **)((byte *)actor + 0x94) = bounds->pixels;
    func_8003196C(bounds, render);
    actor->render = render;
    actor->bounds = bounds;
    actor->x += x - g_current_controller->args[4];
    actor->y += y - g_current_controller->args[5];
    g_current_controller->args[5] = saved5;
    g_current_controller->args[4] = saved4;
}
