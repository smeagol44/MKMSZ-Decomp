#include "action_calls.h"

extern short *field_800C11D4;
extern short field_800C1330[];

void pad_queue_button_edges(u32 mask, int base)
{
    int i = 0;
    while (mask) {
        if (mask & 1) {
            if (field_800C11D4 >= field_800C1330)
                return;
            *field_800C11D4 = i + base;
            field_800C11D4++;
        }
        mask = (mask & ~1) >> 1;
        i++;
    }
}
