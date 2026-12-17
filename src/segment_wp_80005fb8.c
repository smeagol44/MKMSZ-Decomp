#include "actors.h"
extern void func_80008430(void), func_80008B48(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
int func_80005FB8(u16 count, int (*test)(void))
{
    g_current_controller->saved_entry = (Process)func_80005FB8;
    func_80008430();
    do {
        animation_rate_advance();
        func_80008B48();
        if ((u16)test() == 0x4000) return 0x8000;
        controller_wait(1);
    } while (--count);
    return 0x4000;
}
