#include "action_calls.h"

void func_802EE25C(void)
{
    for (;;) {
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(((u16 *)&g_current_controller->arg0)[1]);
    }
}
