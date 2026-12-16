#include "actors.h"
extern void controller_wait(int ticks);
extern u16 func_800318E4(void);
void func_80031108(int delay)
{
    while ((func_800318E4() & 3) != 2)
        controller_wait((u16)delay);
}
