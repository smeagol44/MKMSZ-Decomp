#include "actors.h"
#include "restart.h"
extern void func_800328FC(Actor *);
extern Process field_800A14E0[];

void func_80059690(u16 idx)
{
    if (idx > 21) {
        func_800328FC(g_current_controller->actor);
    } else {
        RESUME(field_800A14E0[idx]);
    }
}
