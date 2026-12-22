#include "action_calls.h"

int actor_test_current_kind(u32 kind)
{
    if (g_current_controller->actor->field78 == kind)
        return 0x8000;
    return 0x4000;
}

int player_wait_jump_direction(void)
{
    int attempts = 3;

    do {
        u16 keys = *g_current_controller->input;
        if ((keys & 0x3000) == 0x3000)
            return 1;
        if ((keys & 0x9000) == 0x9000)
            return 2;
        controller_wait(1);
    } while (--attempts > 0);
    return 0;
}
