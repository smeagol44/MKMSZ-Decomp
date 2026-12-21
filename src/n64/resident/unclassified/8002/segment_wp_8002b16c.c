#include "actors.h"

int func_8002B16C(void)
{
    if (*g_current_controller->input & 8) return 0x8000;
    return 0x4000;
}
