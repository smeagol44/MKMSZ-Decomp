#include "actors.h"
extern short difficulty;
int enemy_level_at_least_two(void)
{
    if (difficulty + g_current_controller->difficulty_bias < 2)
        return 0x4000;
    return 0x8000;
}
