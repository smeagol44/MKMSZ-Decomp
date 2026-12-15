#include "actors.h"
extern byte *field_800C2568;

int func_802EF288(void)
{
    int y = player_actor->y >> 8;
    int t = *(int *)(field_800C2568 + 0x7EC);
    return ((y - t) < 0 ? (t - y) : (y - t)) < 100;
}
