#include "actors.h"
extern void func_80008430(void), enemy_poll_reactions(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
int enemy_poll_until_no(u16 count, int (*test)(void))
{
    g_current_controller->saved_entry = (Process)enemy_poll_until_no;
    func_80008430();
    do {
        animation_rate_advance();
        enemy_poll_reactions();
        if ((u16)test() == 0x4000) return 0x8000;
        controller_wait(1);
    } while (--count);
    return 0x4000;
}
