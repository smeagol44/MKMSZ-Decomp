#include "actors.h"
int combo_test_facing_right(void)
{
    if (g_current_controller->actor->render & 0x10) return 0x4000;
    return 0x8000;
}
