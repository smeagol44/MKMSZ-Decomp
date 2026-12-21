#include "actors.h"
extern int func_80031DDC(Controller *);
int decision_test_player_approaching(void)
{
    int v = *(int *)((byte *)g_player_controller->actor + 0x58);
    if (v == 0) return 0x4000;
    if (v > 0) {
        if (func_80031DDC(g_current_controller) == 0x8000) return 0x4000;
        return 0x8000;
    }
    if (func_80031DDC(g_current_controller) == 0x8000) return 0x8000;
    return 0x4000;
}
