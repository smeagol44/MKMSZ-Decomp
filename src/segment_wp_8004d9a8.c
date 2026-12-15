#include "actors.h"
extern byte *func_8002FE54(u16 bank, short index);
extern void func_80030400(u16);
void func_8004D9A8(u16 arg)
{
    u16 lo = arg & 0xFF;
    u16 hi = arg >> 8;
    if (hi & 0x80) {
        func_8002FE54(1, hi & 0x7F);
    } else {
        func_8002FE54(0, hi);
    }
    func_80030400(lo);
}
