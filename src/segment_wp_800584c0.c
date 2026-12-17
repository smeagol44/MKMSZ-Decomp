#include "action_calls.h"
extern void func_80053028(int, int, int, int);
extern signed char func_80064FA4(void);
extern void func_80064B98(int, int, int, int, int);
extern void func_80031070(u16);
extern void func_80028794(int);
void func_800584C0(void)
{
    func_80053028(0, 0, 1, 0);
    func_80064B98(6, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_8002FE54(0, 0x1E);
    func_80031070(1);
    func_80031070(1);
    for (;;)
        func_80028794(0x100);
}
