#include "actors.h"
extern u32 controller_other_player_action(Controller *c);
int decision_test_player_attacking(void)
{
    u32 t = controller_other_player_action(g_current_controller) & 0xFF00;
    if (t == 0x100 || t == 0x200) return 0x8000;
    return 0x4000;
}
