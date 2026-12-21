#include "actors.h"
extern int func_80008A30(void);
extern void enemy_block(void);
extern void func_800066C4(void);
#include "restart.h"

void func_8000AB48(void)
{
    if ((u16)func_80008A30() == 0x8000)
        RESUME_WITH_TARGET(enemy_block)
    else
        RESUME_WITH_TARGET(func_800066C4)
}
