#include "action_calls.h"

void func_80057A7C(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 5 : 6, 0, sfx_pan_from_view());
}
