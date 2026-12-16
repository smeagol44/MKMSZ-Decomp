#include "actors.h"
extern void func_8000B7A8(u16 value);
extern void func_80055F7C(Actor *);
int func_8000B71C(u16 value)
{
    func_80055F7C(g_current_controller->actor);
    g_current_controller->args[1] = 0;
    func_8000B7A8(value);
    func_8000B7A8(value);
    func_8000B7A8(value);
    func_8000B7A8(value);
    func_8000B7A8(value);
    func_8000B7A8(value);
    if (!g_current_controller->args[1]) return 2;
    return 1;
}
