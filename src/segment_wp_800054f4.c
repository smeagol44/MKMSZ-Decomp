#include "actors.h"
extern short difficulty;
int func_800054F4(void)
{
    if (difficulty + g_current_controller->field6D0 < 2)
        return 0x4000;
    return 0x8000;
}
