#include "action_calls.h"

void func_800579D4(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 39 : 40, 0, sfx_pan_from_view());
}
