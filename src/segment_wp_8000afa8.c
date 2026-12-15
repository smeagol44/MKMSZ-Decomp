#include "actors.h"
extern int func_80008AF8(void);
extern void func_80008320(void);
extern void func_80005524(void);
#include "restart.h"

void func_8000AFA8(void)
{
    if ((u16)func_80008AF8() == 0x8000)
        RESUME_WITH_TARGET(func_80008320)
    else
        RESUME_WITH_TARGET(func_80005524)
}
