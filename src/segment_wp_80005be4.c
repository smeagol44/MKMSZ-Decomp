#include "actors.h"
extern void func_80007C48(void);
extern void func_80008590(void);
extern void func_80008B48(void);
extern void func_8000B898(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
extern void func_80031EF0(Actor *actor);
extern int func_800343E8(void);
void func_80005BE4(u16 count, int (*fn)(void))
{
    g_current_controller->saved_entry = (Process)func_80005BE4;
    func_80031EF0(g_current_controller->actor);
    func_80008590();
    do {
        if ((u16)func_800343E8() == 0x4000) func_80007C48();
        controller_wait(1);
        func_8000B898();
        animation_rate_advance();
        func_80008B48();
        if ((u16)fn() == 0x8000) break;
    } while (--count);
}
