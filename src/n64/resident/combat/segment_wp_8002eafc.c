#include "player_input.h"
extern u16 second_pad_buttons[];
/* The four direct run checks pass the actor. This code selects the input
 * from the controller type alone. */
int input_test_run(Actor *unused)
{
    u16 *input = second_pad_buttons;
    if (g_current_controller->type == 1)
        input = &second_pad_buttons[1];
    if (!(*input & 4))
        return 0x4000;
    return 0x8000;
}
