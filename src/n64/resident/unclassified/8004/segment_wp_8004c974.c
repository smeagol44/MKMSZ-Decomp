#include "action_calls.h"
extern int controller_opponent_side(Controller *);
extern void func_8004C9F0(void);

void func_8004C974(void)
{
    if (controller_opponent_side(g_current_controller) == 0x4000)
        g_current_controller->args[7] = 0x56;
    else
        g_current_controller->args[7] = -0x56;
    func_8004C9F0();
}
