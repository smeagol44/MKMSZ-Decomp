#include "actors.h"

extern volatile u32 field_802C0CE8;
extern u16 field_802E824A;
extern u32 field_800C1144;

void func_8002B08C(void)
{
    u32 *last = &field_800C1144;
    if ((int)(field_802C0CE8 - *last) < 0x41) field_802E824A++;
    *last = field_802C0CE8;
}
