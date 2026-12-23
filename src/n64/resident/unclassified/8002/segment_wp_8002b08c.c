#include "actors.h"

extern volatile u32 game_clock;
extern u16 rapid_jump_count;
extern u32 last_jump_time;

void input_count_rapid_jumps(void)
{
    u32 *last = &last_jump_time;
    if ((int)(game_clock - *last) < 0x41) rapid_jump_count++;
    *last = game_clock;
}
