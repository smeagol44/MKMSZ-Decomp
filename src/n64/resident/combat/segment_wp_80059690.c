#include "actors.h"
#include "restart.h"
extern void action_exit(Actor *);
extern Process field_800A14E0[];

void func_80059690(u16 idx)
{
    if (idx > 21) {
        action_exit(g_current_controller->actor);
    } else {
        RESUME(field_800A14E0[idx]);
    }
}
