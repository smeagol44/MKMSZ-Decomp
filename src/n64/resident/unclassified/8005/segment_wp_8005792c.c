#include "action_calls.h"

void sfx_play_hit_11_or_12(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 11 : 12, 0, sfx_pan_from_view());
}
