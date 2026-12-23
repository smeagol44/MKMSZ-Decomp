#include "actors.h"
int controller_is_player(void) {
    if (g_current_controller->control_flags & 1) return 0x8000;
    return 0x4000;
}
