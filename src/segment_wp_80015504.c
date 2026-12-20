#include "actors.h"

extern void controller_exit_current(void);

void func_80015504(void)
{
    volatile int count;
    count += 1;
    controller_exit_current();
}
