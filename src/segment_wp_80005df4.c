#include "actors.h"
#include "restart.h"
extern void func_80008430(void), func_80008B48(void), func_8000B898(void);
extern void controller_wait(int), animation_rate_advance(void);
extern int func_800343E8(void);
extern void func_80007C48(void);

void func_80005DF4(u16 ticks)
{
    g_current_controller->saved_entry = (Process)func_80005DF4;
    func_80008430();
    do {
        animation_rate_advance();
        if (!g_current_controller->field6AC) func_80008B48();
        func_8000B898();
        if ((u16)func_800343E8() == 0x4000) RESUME(func_80007C48);
        controller_wait(1);
    } while (--ticks);
}
