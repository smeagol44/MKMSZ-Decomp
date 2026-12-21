#include "action_calls.h"
extern int func_80031DDC(Controller *);
extern void func_800471C0(int, int, int);

int func_80048A5C(int arg0, int arg1)
{
    Actor *actor = g_current_controller->actor;
    u16 side = 0x10;
    u16 r = func_80031DDC(g_current_controller);
    if (r == 0x8000)
        side = 0;
    else if (r == 0)
        goto out;
    if (side == (actor->render & 0x10))
        return 0x4000;
    animation_select_stream(0, 3);
    animation_advance((byte *)actor);
    func_800471C0(arg0, arg1, 2);
    animation_advance((byte *)actor);
    func_800471C0(arg0, arg1, 2);
    animation_advance((byte *)actor);
    func_800471C0(arg0, arg1, 2);
    animation_select_stream(0, 0);
    return 0x8000;
out:;
}
