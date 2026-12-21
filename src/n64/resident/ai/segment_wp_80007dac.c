#include "actors.h"
#include "restart.h"
extern int func_80031DDC(Controller *);
extern void func_80005524(void), func_80007EAC(void);
void func_80007DAC(void)
{
    if (func_80031DDC(g_current_controller) == 0x8000) {
        RESUME_WITH_TARGET(func_80007EAC);
    } else {
        RESUME_WITH_TARGET(func_80005524);
    }
}
