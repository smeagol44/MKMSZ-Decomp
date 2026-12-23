#include "action_calls.h"

void sfx_play_hit_5_or_6(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 5 : 6, 0, sfx_pan_from_view());
}
