#include "actors.h"

extern void func_80028564(void);

void func_80015504(void)
{
    volatile int count;
    count += 1;
    func_80028564();
}
