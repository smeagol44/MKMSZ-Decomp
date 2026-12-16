#include "actors.h"
#define ABS(x) ((x) < 0 ? -(x) : (x))
void func_802EF344(void) {
    g_current_controller->actor->phase = 0;
    g_current_controller->actor->step = 0x1400;
    for (;;) {
        g_current_controller->actor->phase += g_current_controller->actor->step;
        if (ABS((int)g_current_controller->actor->phase) == 0xC800)
            g_current_controller->actor->step = -g_current_controller->actor->step;
        controller_wait(2);
    }
}
