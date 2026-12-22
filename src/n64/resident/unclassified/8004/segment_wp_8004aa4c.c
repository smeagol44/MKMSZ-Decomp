#include "actors.h"
#include "restart.h"
extern void action_exit(Actor *);
extern Process field_800A1050[];
void special_transfer(u16 idx)
{
    if (idx >= 3) {
        action_exit(g_current_controller->actor);
        return;
    }
    RESUME(field_800A1050[idx]);
}
