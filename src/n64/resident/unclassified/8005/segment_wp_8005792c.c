#include "action_calls.h"

void func_8005792C(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 11 : 12, 0, sfx_pan_from_view());
}
