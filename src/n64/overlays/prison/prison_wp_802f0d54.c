#include "action_calls.h"

void prison_player_hold_capture(void)
{
    for (;;) {
        animation_rate_advance();
        controller_wait(2);
    }
}
