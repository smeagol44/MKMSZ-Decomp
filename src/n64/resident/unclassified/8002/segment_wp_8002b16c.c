#include "actors.h"

int player_test_block_input(void)
{
    if (*g_current_controller->input & 8) return 0x8000;
    return 0x4000;
}
