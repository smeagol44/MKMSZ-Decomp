#include "actors.h"
#include "restart.h"
extern int controller_opponent_side(Controller *);
extern void func_80005524(void), func_80007EAC(void);
void func_80007DAC(void)
{
    if (controller_opponent_side(g_current_controller) == 0x8000) {
        RESUME_WITH_TARGET(func_80007EAC);
    } else {
        RESUME_WITH_TARGET(func_80005524);
    }
}
