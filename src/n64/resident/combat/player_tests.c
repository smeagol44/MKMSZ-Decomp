#include "action_calls.h"

int func_8002B0D4(u32 kind)
{
    if (g_current_controller->actor->field78 == kind)
        return 0x8000;
    return 0x4000;
}

int func_8002B234(void)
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
