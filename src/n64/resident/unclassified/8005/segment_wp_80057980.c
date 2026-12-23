#include "action_calls.h"

void func_80057980(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 37 : 38, 0, sfx_pan_from_view());
}
