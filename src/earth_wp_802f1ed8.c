#include "actors.h"
extern void controller_wait(int ticks);

void func_802F1ED8(void)
{
    for (;;)
        controller_wait(0x3C);
}
