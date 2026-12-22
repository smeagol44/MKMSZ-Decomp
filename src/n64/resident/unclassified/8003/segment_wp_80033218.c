#include "actors.h"
extern void controller_wait(int ticks);
extern void action_begin(Actor *actor);
extern void action_run_recovery(u16 action, u16 ticks);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);
extern void func_80064B98(int, int, int, int, int);
extern int action_run_strike_window(int, int, int, int, int, int);
void player_roundhouse(void)
{
    action_begin(g_current_controller->actor);
    gameplay_sfx_wrapper(0x12, 0, func_80064FA4());
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    g_current_controller->field6C2 = 4;
    if ((u16)action_run_strike_window(1, 4, 0x10D, 0x14, 1, 4) == 0x8000) {
        controller_wait(8);
        action_run_recovery(0x600, 7);
    } else {
        action_run_recovery(0x600, 5);
    }
}
