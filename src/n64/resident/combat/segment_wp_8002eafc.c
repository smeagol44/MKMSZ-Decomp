#include "player_input.h"
extern u16 field_800BF2EC[];
/* The four direct run checks pass the actor. This code selects the input
 * from the controller type alone. */
int input_test_run(Actor *unused)
{
    u16 *input = field_800BF2EC;
    if (g_current_controller->type == 1)
        input = &field_800BF2EC[1];
    if (!(*input & 4))
        return 0x4000;
    return 0x8000;
}
