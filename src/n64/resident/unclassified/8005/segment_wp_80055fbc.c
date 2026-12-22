#include "actors.h"
int controller_is_player(void) {
    if (g_current_controller->field6BE & 1) return 0x8000;
    return 0x4000;
}
