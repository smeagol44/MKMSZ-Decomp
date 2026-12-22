#include "actors.h"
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
    if (field_800A10D8[a->field78] && !D_802909E6) {
        fighter_show_in_front();
        combo_run(field_800A10D8[a->field78]);
    }
    g_current_controller->action = 0x601;
    if ((u16)r == 0x8000) controller_wait(0xF);
    action_run_recovery(0, 6);
}
