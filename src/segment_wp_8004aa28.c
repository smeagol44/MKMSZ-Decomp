#include "actors.h"
extern u32 field_802C0CE8;
u16 func_8004AA28(u16 *p)
{
    u16 v = *p;
    if (v == 0) return 0x780;
    return field_802C0CE8 - v;
}
