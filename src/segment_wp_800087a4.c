#include "actors.h"
extern u32 func_80034B14(Controller *c);
int func_800087A4(void)
{
    u32 t = func_80034B14(g_current_controller) & 0xFF00;
    if (t == 0x100 || t == 0x200) return 0x8000;
    return 0x4000;
}
