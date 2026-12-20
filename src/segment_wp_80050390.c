#include "action_calls.h"
extern void func_80053028(int, int, int, int), func_80032734(Controller *, Actor *, int),
    animation_play_primary(u16, short);
extern signed char func_80064FA4(void);
extern void func_80064B98(int, int, int, int, int);
extern void func_80064D08(int, int, int, signed char);
extern void func_800572C4(Actor *), func_80052E88(void), func_8005338C(void);
extern int func_80034A20(void), func_80055FBC(void);
extern void actor_clear_motion(Actor *), func_800328FC(Actor *);
void func_80050390(void)
{
    func_80064D08(3, 2, 0, func_80064FA4());
    func_80064B98(4, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_800572C4(g_current_controller->actor);
    func_80053028(0, (int)func_8005338C, 1, (int)func_80052E88);
    func_80032734(g_current_controller, g_current_controller->actor, 0x39999);
    if ((u16)func_80034A20() == 0x4000)
        animation_play_primary(3, 0x1D);
    else
        animation_play_primary(3, 7);
    actor_clear_motion(g_current_controller->actor);
    func_800328FC(g_current_controller->actor);
    if ((u16)func_80055FBC() == 0x8000)
        func_800328FC(g_current_controller->actor);
}
