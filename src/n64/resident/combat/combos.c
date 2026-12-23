/* Combo button tests and the punch and kick combos. */
#include "action_calls.h"
#include "actors.h"

extern int controller_test_back_input(Controller *);
extern int controller_test_toward_input(Controller *);
extern int controller_test_input(Controller *, int);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_skip_phases(u16);
extern short field_802E8294[];
extern short field_802E7E04[];
extern short field_800C11D0[];
extern short field_800C1240[];
extern short field_800C11EE[];
extern int action_run_strike_window(int, int, int, int, int, int);
extern void action_run_recovery(u16 action, u16 ticks);
extern void action_begin(Actor *actor);
extern void fighter_show_in_front(void);
extern void combo_run(int);
extern int field_800A10D8[];
extern short D_802909E6;

void player_kick_combo(void)
{
    Actor *a = g_current_controller->actor;
    int r;
    action_begin(a);
    r = action_run_strike_window(2, 1, 0x109, 0x13, 1, 0xE);
    if (field_800A10D8[a->kind] && !D_802909E6) {
        fighter_show_in_front();
        combo_run(field_800A10D8[a->kind]);
    }
    g_current_controller->action = 0x601;
    if ((u16)r == 0x8000) controller_wait(0xF);
    action_run_recovery(0, 6);
}

void combo_select_animation(u16 arg)
{
    u16 lo = arg & 0xFF;
    u16 hi = arg >> 8;
    if (hi & 0x80) {
        animation_select_stream(1, hi & 0x7F);
    } else {
        animation_select_stream(0, hi);
    }
    animation_skip_phases(lo);
}

void combo_clear_presses(void)
{
    g_current_controller->arg0 = player_actor != g_current_controller->actor;
    field_802E8294[g_current_controller->arg0] = 0;
    field_802E7E04[g_current_controller->arg0] = 0;
    field_800C11D0[g_current_controller->arg0] = 0;
    field_800C1240[g_current_controller->arg0] = 0;
    field_800C11EE[g_current_controller->arg0] = 0;
}

void combo_test_store_controller(void)
{
    g_current_controller->field68C = g_current_controller;
}

int combo_test_never(void)
{
    return 0x4000;
}

int combo_test_back(void)
{
    return controller_test_back_input(g_current_controller) & 0xFFFF;
}

int combo_test_up(void)
{
    return controller_test_input(g_current_controller, 0x1000) & 0xFFFF;
}

int combo_test_down(void)
{
    return controller_test_input(g_current_controller, 0x4000) & 0xFFFF;
}

int combo_test_toward(void)
{
    return controller_test_toward_input(g_current_controller) & 0xFFFF;
}
