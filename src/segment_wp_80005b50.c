#include "actors.h"
extern int func_80031DDC(Controller *);
void func_80005B50(void)
{
    int v;
    if (func_80031DDC(g_current_controller) == 0x4000) {
        v = 0x39999;
        g_current_controller->args[4] = 0x64CCC;
        g_current_controller->records = (void *)0x1A;
        g_current_controller->args[7] = v;
        g_current_controller->arg0 = 0x1B;
    } else {
        v = -0x39999;
        g_current_controller->args[4] = -0x64CCC;
        g_current_controller->arg0 = 0x1A;
        g_current_controller->args[7] = v;
        g_current_controller->records = (void *)0x1B;
    }
}
