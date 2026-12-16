#include "actors.h"
extern u32 func_80034B14(Controller *);
int func_80008740(void) {
    if (func_80034B14(g_current_controller) == 0x503) return 0x8000;
    return 0x4000;
}
