#include "actors.h"
#include "restart.h"
extern int func_80004D18(void);
extern void func_80008530(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
extern void func_80031EF0(Actor *actor);
extern void func_80008B48(void);
extern int func_800343E8(void);
extern void func_80007C48(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
int func_80004BA0(u16 count, short limit)
{
    int a, b;
    g_current_controller->saved_entry = (Process)func_80004BA0;
    func_80031EF0(g_current_controller->actor);
    func_80008530();
    do {
        if ((u16)func_800343E8() == 0x4000) RESUME(func_80007C48);
        controller_wait(1);
        animation_rate_advance();
        func_80008B48();
        a = g_current_controller->actor->x >> 8;
        b = g_player_controller->actor->x >> 8;
        if (ABS(a - b) > limit) break;
    } while (--count);
    return func_80004D18() & 0xFFFF;
}
