#include "actors.h"
extern void enemy_turn_then_end(void);
extern void func_80008590(void);
extern void enemy_poll_reactions(void);
extern void func_8000B898(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);
extern void func_80031EF0(Actor *actor);
extern int func_800343E8(void);
void enemy_step_forward_until(u16 count, int (*fn)(void))
{
    g_current_controller->saved_entry = (Process)enemy_step_forward_until;
    func_80031EF0(g_current_controller->actor);
    func_80008590();
    do {
        if ((u16)func_800343E8() == 0x4000) enemy_turn_then_end();
        controller_wait(1);
        func_8000B898();
        animation_rate_advance();
        enemy_poll_reactions();
        if ((u16)fn() == 0x8000) break;
    } while (--count);
}
