#include "actors.h"
int player_floor_test(void);
void controller_wait(int ticks);
void func_80007AAC(u16 ticks)
{
    do {
        controller_wait(1);
        if (!--ticks)
            break;
    } while ((player_floor_test() & 0xFFFF) == 0x8000);
}
