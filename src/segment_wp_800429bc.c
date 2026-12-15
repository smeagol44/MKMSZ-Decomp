#include "actors.h"
extern void func_80032880(Actor *);
extern byte *func_8002FE54(u16, short);
extern void func_80031070(u16);
extern void controller_wait(int);
extern signed char func_80064FA4(void);
extern void func_80064D08(int, int, int, signed char), func_80064B98(int, int, int, int, int);
extern int func_8002BA04(int, int);
typedef struct {
    byte pad[0x4C];
    int field4C;
    int field50;
} View;
extern View *field_800AF340[];

void func_800429BC(void)
{
    int state = 0x4000, i;
    func_80032880(g_current_controller->actor);
    func_80064D08(0x17f, 3, 0, func_80064FA4());
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_8002FE54(1, 6);
    func_80031070(4);
    for (i = 0; i < 5; i++) {
        if (state == 0x4000)
            state = (u16)func_8002BA04(
                field_800AF340[g_current_controller->actor->field78]->field4C, 0);
        controller_wait(1);
    }
    func_80064D08(0x17f, 3, 0, func_80064FA4());
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80031070(4);
    state = 0x4000;
    for (i = 0; i < 5; i++) {
        if (state == 0x4000)
            state = (u16)func_8002BA04(
                field_800AF340[g_current_controller->actor->field78]->field50, 0);
        controller_wait(1);
    }
    controller_wait(30);
    func_80031070(4);
}
