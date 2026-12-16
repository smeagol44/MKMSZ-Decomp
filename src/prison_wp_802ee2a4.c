#include "action_calls.h"
typedef struct { int w[16]; } Block40;

void func_802EE2A4(void)
{
    for (;;) {
        *(Block40 *)((byte *)g_current_controller->actor + 0x60) = *(Block40 *)((byte *)g_current_controller->records + 0x60);
        controller_wait(((u16 *)&g_current_controller->arg0)[1]);
    }
}
