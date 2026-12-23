#include "actors.h"
extern u32 controller_other_player_action(Controller *);
int decision_test_player_special_class(void) {
    if ((controller_other_player_action(g_current_controller) & 0xFF00) == 0x200) return 0x8000;
    return 0x4000;
}
