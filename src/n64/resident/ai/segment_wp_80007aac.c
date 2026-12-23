#include "actors.h"
int player_floor_test(void);
void controller_wait(int ticks);
void enemy_wait_while_player_airborne(u16 ticks)
{
    do {
        controller_wait(1);
        if (!--ticks)
            break;
    } while ((player_floor_test() & 0xFFFF) == 0x8000);
}
