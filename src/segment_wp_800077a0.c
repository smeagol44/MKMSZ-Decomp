#include "actors.h"
extern void func_80032880(Actor *a);
extern void func_8002FE54(int, short);
extern void func_80028C68(void);
extern signed char func_80064FA4(void);
extern void func_80064B98(int, int, int, int, int);
extern void func_80031070(u16);
extern int func_8002BA04(int id, int mode);
extern int *field_800AF340[];
extern void func_80028794(int);
extern void func_800303D8(void);
void func_800077A0(u16 action, u16 index, short anim)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->field6A6 = action;
    func_80032880(actor);
    func_8002FE54(0, anim);
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80031070(3);
    if ((u16)func_8002BA04(field_800AF340[actor->field78][index], 0) == 0x8000) func_80028794(8);
    else func_80028794(12);
    func_800303D8();
    func_800303D8();
    func_80031070(2);
}
