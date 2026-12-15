#include "actors.h"
extern short field_800C1F80[];
void func_800615D8(short v)
{
    int i;
    for (i = 0; i < 0x241; i++) field_800C1F80[i] = v;
}
