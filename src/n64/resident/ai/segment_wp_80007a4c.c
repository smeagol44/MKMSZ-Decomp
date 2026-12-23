#include "actors.h"
extern void controller_wait(int ticks);
extern int decision_test_player_attacking(void);
void enemy_wait_while_player_attacks(u16 count)
{
    do {
        controller_wait(1);
        if (!--count) break;
    } while ((u16)decision_test_player_attacking() == 0x8000);
}
