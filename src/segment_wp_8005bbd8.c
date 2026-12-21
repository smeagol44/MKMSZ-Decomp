#include "action_calls.h"
#include "paired_animation.h"
void throw_wait_for_action_change(void)
{
    g_current_controller->action = ACTION_HELD;
    do {
        controller_wait(1);
    } while (g_current_controller->args[7] == g_current_controller->field640->action);
    g_current_controller->actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : g_current_controller->actor->y;
    func_800328FC(g_current_controller->actor);
}
