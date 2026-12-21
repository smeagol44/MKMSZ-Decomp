#include "actors.h"
extern byte *animation_select_stream(u16 bank, short index);
extern void func_80030400(u16);
void func_8004D9A8(u16 arg)
{
    u16 lo = arg & 0xFF;
    u16 hi = arg >> 8;
    if (hi & 0x80) {
        animation_select_stream(1, hi & 0x7F);
    } else {
        animation_select_stream(0, hi);
    }
    func_80030400(lo);
}
