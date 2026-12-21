#include "actors.h"
extern void controller_wait(int ticks);
extern int func_800087A4(void);
void func_80007A4C(u16 count)
{
    do {
        controller_wait(1);
        if (!--count) break;
    } while ((u16)func_800087A4() == 0x8000);
}
