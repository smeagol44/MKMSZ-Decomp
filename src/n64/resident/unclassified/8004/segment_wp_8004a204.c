#include "actors.h"
int func_8004A204(void)
{
    if (g_current_controller->actor->render & 0x10) return 0x4000;
    return 0x8000;
}
