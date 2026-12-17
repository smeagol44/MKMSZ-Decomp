#include "actors.h"

int func_8000609C(u16 count, int (*test)(void))
{
    do {
        controller_wait(1);
        if ((u16)test() == 0x8000) return 0x8000;
    } while (--count);
    return 0x4000;
}
