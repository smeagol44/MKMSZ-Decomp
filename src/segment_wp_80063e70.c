#include "actors.h"
extern volatile int stage_id;
extern byte *volatile field_80111EA8;
extern byte *field_801AF418;
void func_80063E70(void)
{
    register int s __asm__("$4") = stage_id;
    field_801AF418 = field_80111EA8;
}
