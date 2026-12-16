#include "action_calls.h"
void func_8005BBD8(void)
{
    g_current_controller->action = 0x504;
    do {
        controller_wait(1);
    } while (g_current_controller->args[7] == g_current_controller->field640->action);
    g_current_controller->actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : g_current_controller->actor->y;
    func_800328FC(g_current_controller->actor);
}
