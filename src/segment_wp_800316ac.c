#include "actors.h"

extern int animation_advance(byte *);
extern void controller_wait(int);

void func_800316AC(u16 delay, u16 count)
{
    do {
        if ((animation_advance((byte *)g_current_controller->actor) & 0xFFFF) == 2) break;
        controller_wait(delay);
    } while (--count);
}
