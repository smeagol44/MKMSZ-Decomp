#include "action_calls.h"

void sfx_play_hit_3_or_4(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 3 : 4, 0, sfx_pan_from_view());
}
