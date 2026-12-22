#include "action_calls.h"
#include "restart.h"
extern Process field_800A1540[];

void throw_run_by_kind(void)
{
    field_800BF308 = 1;
    RESUME(field_800A1540[g_current_controller->actor->field78]);
}
