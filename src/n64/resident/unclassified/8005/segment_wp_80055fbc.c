#include "actors.h"
int func_80055FBC(void) {
    if (g_current_controller->field6BE & 1) return 0x8000;
    return 0x4000;
}
