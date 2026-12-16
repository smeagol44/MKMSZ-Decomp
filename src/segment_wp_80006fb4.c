#include "actors.h"
extern void controller_wait(int ticks);
extern int func_8002BA04(int id, int mode);
extern byte *func_8002FE54(u16 bank, short index);
extern void func_80030378(short index);
extern void func_800303D8(void);
extern void func_80031070(u16 ticks);
extern void func_80032880(Actor *actor);
extern int *field_800AF340[];

void func_80006FB4(u16 count, u16 delay, u16 entry, short index)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->field6A6 = delay;
    func_80032880(actor);
    func_8002FE54(0, index);
    for (;;) {
        func_80031070(3);
        if ((u16)func_8002BA04(field_800AF340[actor->field78][entry], 0) == 0x4000 || --count == 0) {
            func_80030378(index);
            func_800303D8();
            func_800303D8();
            break;
        }
        controller_wait(g_current_controller->field6A6);
        func_80031070(3);
        if ((u16)func_8002BA04(field_800AF340[actor->field78][entry], 0) == 0x4000 || --count == 0) {
            func_80030378(index);
            func_800303D8();
            func_800303D8();
            func_800303D8();
            break;
        }
        controller_wait(g_current_controller->field6A6);
    }
    func_80031070(3);
}
