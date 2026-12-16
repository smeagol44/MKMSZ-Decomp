#include "actors.h"
extern void controller_wait(int ticks);
extern int func_8002B0F8(u16);
extern int func_8002B9D4(void);
int func_8002B948(u16 count, int x)
{
    int r;
    do {
        controller_wait(1);
        if (x >= 0) x = (short)func_8002B0F8(x);
        r = func_8002B9D4();
        g_current_controller->arg0 = r;
        if (r != *(int *)&g_current_controller->pad688) return 0x8000;
    } while (--count);
    return 0x4000;
}
