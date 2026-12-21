#include "actors.h"
#include "restart.h"
extern void action_exit(Actor *);
extern Process field_800A1050[];
void func_8004AA4C(u16 idx)
{
    if (idx >= 3) {
        action_exit(g_current_controller->actor);
        return;
    }
    RESUME(field_800A1050[idx]);
}
