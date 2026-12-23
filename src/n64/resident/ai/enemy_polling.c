#include "actors.h"
#include "restart.h"

extern void enemy_resume_idle(void), enemy_poll_reactions(void), enemy_movement_hook_stub(void);
extern int actor_faces_player(void);
extern void enemy_turn_then_end(void);
extern void controller_wait(int ticks);
extern void animation_rate_advance(void);

void enemy_idle_for(u16 ticks)
{
    g_current_controller->saved_entry = (Process)enemy_idle_for;
    enemy_resume_idle();
    do {
        animation_rate_advance();
        if (!g_current_controller->engage_blocked) enemy_poll_reactions();
        enemy_movement_hook_stub();
        if ((u16)actor_faces_player() == 0x4000) RESUME(enemy_turn_then_end);
        controller_wait(1);
    } while (--ticks);
}

int enemy_poll_until_yes(u16 count, int (*test)(void))
{
    g_current_controller->saved_entry = (Process)enemy_poll_until_yes;
    enemy_resume_idle();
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

int enemy_poll_until_no(u16 count, int (*test)(void))
{
    g_current_controller->saved_entry = (Process)enemy_poll_until_no;
    enemy_resume_idle();
    do {
        animation_rate_advance();
        enemy_poll_reactions();
        if ((u16)test() == 0x4000) return 0x8000;
        controller_wait(1);
    } while (--count);
    return 0x4000;
}
