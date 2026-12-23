#include "action_calls.h"

u16 pad_remap_buttons(u16 mask, u16 *table)
{
    u16 result = 0;
    short i;
    for (i = 0; i < 16; i++) {
        if (mask & 1)
            result |= table[i];
        mask >>= 1;
    }
    return result;
}
