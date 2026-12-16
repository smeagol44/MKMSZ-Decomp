#include "actors.h"
extern void func_80028564(void);
extern void controller_wait(int ticks);

void func_802ECFE4(void)
{
    *(int *)(g_current_controller->arg0 + 0x44) = 10;
    while ((short)(*(int *)&g_current_controller->records)--)
        controller_wait(2);
    *(int *)(g_current_controller->arg0 + 0x44) = 0;
    func_80028564();
}
