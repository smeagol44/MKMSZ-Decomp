#include "actors.h"
extern u16 field_800BF2EC[];
int func_8002EAFC(void)
{
    u16 *input = field_800BF2EC;
    if (g_current_controller->type == 1)
        input = &field_800BF2EC[1];
    if (!(*input & 4))
        return 0x4000;
    return 0x8000;
}
