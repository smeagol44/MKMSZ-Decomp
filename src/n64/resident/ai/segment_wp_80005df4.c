#include "actors.h"
#include "restart.h"
extern void func_80008430(void), enemy_poll_reactions(void), func_8000B898(void);
extern void controller_wait(int), animation_rate_advance(void);
extern int func_800343E8(void);
extern void enemy_turn_then_end(void);

void enemy_idle_for(u16 ticks)
{
    g_current_controller->saved_entry = (Process)enemy_idle_for;
    func_80008430();
    do {
        animation_rate_advance();
        if (!g_current_controller->field6AC) enemy_poll_reactions();
        func_8000B898();
        if ((u16)func_800343E8() == 0x4000) RESUME(enemy_turn_then_end);
        controller_wait(1);
    } while (--ticks);
}
