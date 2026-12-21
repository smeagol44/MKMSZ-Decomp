#include "actors.h"
extern void func_80008430(void);
extern void enemy_poll_reactions(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);

int enemy_poll_until_yes(u16 count, int (*test)(void))
{
    g_current_controller->saved_entry = (Process)enemy_poll_until_yes;
    func_80008430();
    do {
        animation_rate_advance();
        controller_wait(1);
        enemy_poll_reactions();
        if ((u16)test() == 0x8000) {
            return 0x8000;
        }
    } while (--count);
    return 0x4000;
}
