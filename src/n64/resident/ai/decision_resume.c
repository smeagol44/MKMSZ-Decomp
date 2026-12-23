#include "action_calls.h"
#include "restart.h"
#include "moving_record.h"
extern void enemy_select_band(void);
extern void func_80004D44(void);
extern void enemy_roll_idle(void);
extern void func_800062E8(void);
extern void enemy_turn_then_end(void);
extern void func_80008408(void);
extern int func_80008740(void);
extern void enemy_poll_reactions(void);
extern void func_8000B85C(int);
extern void func_8000B898(void);
extern void func_8000BB00(void);
extern void fighter_loop_idle(void);
extern int func_800343E8(void);
extern int fighter_is_low(void);
extern void func_80048604(void);
extern void shinnok_decide(void);
extern void func_80054038(void);

void enemy_decide(void)
{
    if (g_current_controller->actor->kind == 0x1D) {
        if (g_current_controller->actor->tag == 0x40) {
            RESUME_WITH_TARGET(func_80048604);
        } else {
            RESUME_WITH_TARGET(shinnok_decide);
        }
    }
    g_current_controller->saved_entry = enemy_decide;
    if (g_current_controller->field69C != 0) {
        g_current_controller->field69C &= 0x7FFF;
        field_80111FF0[g_current_controller->field69C].flags &= ~0x4000;
        g_current_controller->field69C = 0;
    }
    func_80008408();
    func_8000BB00();
    func_8000B898();
    func_80054038();
    enemy_poll_reactions();
    fighter_loop_idle();
    if (!(g_player_controller->trait_flags & 0x1000) && ((func_800343E8() & 0xFFFF) == 0x4000)) {
        RESUME_WITH_TARGET(enemy_turn_then_end);
    }
    func_8000B85C(0x10);
    if ((fighter_is_low() & 0xFFFF) == 0x8000) {
        func_800062E8();
    }
    enemy_roll_idle();
    if ((func_80008740() & 0xFFFF) == 0x8000) {
        RESUME_WITH_TARGET(func_80004D44);
        return;
    }
    if (g_player_controller->action == 0x502) {
        enemy_idle_random();
        return;
    }
    enemy_select_band();
}
