#include "action_calls.h"

extern byte input_map_empty[];

void func_802EEED0(void)
{
    g_current_controller->field69C = -0x21524111;
    actor_set_input_map(g_current_controller->actor, (int) input_map_empty);
    actor_clear_motion(g_current_controller->actor);
    controller_wait(0x2710);
}
