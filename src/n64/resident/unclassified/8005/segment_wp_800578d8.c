#include "action_calls.h"

void sfx_play_hit_9_or_10(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 9 : 10, 0, sfx_pan_from_view());
}
