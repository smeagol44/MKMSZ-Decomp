#include "action_calls.h"

void func_800578D8(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 9 : 10, 0, sfx_pan_from_view());
}
