#include "contact_bounds.h"

int linked_block_input_test(void)
{
    if (*g_current_controller->opponent->input & 8) return 0x8000;
    return 0x4000;
}
