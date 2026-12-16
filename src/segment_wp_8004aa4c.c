#include "actors.h"
#include "restart.h"
extern void func_800328FC(Actor *);
extern Process field_800A1050[];
void func_8004AA4C(u16 idx)
{
    if (idx >= 3) {
        func_800328FC(g_current_controller->actor);
        return;
    }
    RESUME(field_800A1050[idx]);
}
