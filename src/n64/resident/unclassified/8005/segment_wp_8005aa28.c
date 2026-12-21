#include "action_calls.h"
#include "restart.h"
extern Process field_800A1540[];

void func_8005AA28(void)
{
    field_800BF308 = 1;
    RESUME(field_800A1540[g_current_controller->actor->field78]);
}
