#include "actors.h"
extern void func_800572C4(Actor *);
extern void func_80053028(int, int, int, int);
extern void func_80057884(void);
extern void func_80057A7C(void);
extern void func_80051EB0(void);
extern void func_800533C8(void);

void func_80051E3C(void)
{
    func_800572C4(g_current_controller->actor);
    func_80057A7C();
    if (g_current_controller != g_player_controller)
    {
        func_80057884();
    }
    func_80053028(0, (int) func_800533C8, 1, 0);
    func_80051EB0();
}
