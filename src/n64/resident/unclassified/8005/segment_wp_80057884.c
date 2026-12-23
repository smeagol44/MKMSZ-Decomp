#include "action_calls.h"

void func_80057884(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 7 : 8, 0, sfx_pan_from_view());
}
