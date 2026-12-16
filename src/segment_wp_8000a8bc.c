#include "actors.h"
extern u32 func_80034B14(Controller *);
int func_8000A8BC(void) {
    if ((func_80034B14(g_current_controller) & 0xFF00) == 0x200) return 0x8000;
    return 0x4000;
}
