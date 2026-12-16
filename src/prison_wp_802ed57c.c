#include "action_calls.h"
extern int *scene_trigger;
extern volatile byte D_800C2476;
extern volatile byte D_800C2477;

void func_802ED57C(void)
{
    volatile byte *p = &D_800C2476;
    byte a = *p;
    byte b = D_800C2477;
    volatile int *t = scene_trigger;
    int x, y;
    *p = a ^ 1;
    D_800C2477 = b ^ 1;
    x = t[0x44C / 4];
    y = t[0x488 / 4];
    t[0x44C / 4] = x ^ 1;
    ((int *)t)[0x488 / 4] = y ^ 1;
}
