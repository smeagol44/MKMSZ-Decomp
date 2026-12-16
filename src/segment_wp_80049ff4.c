#include "actors.h"
#include "restart.h"
extern void func_800321D0(Actor *, int, int, int, int, int);
extern void func_8004A0AC(void);
void func_80049FF4(void)
{
    g_current_controller->args[4] = 0;
    func_800321D0(g_current_controller->actor, 0, 0, 0x7851, 0xFFF, -1);
    RESUME(func_8004A0AC);
}
