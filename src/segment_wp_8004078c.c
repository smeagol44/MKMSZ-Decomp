#include "action_calls.h"
extern int func_800400E4(void);
extern int func_8002BA04(int, int);
extern void func_80064D08(int, int, int, signed char);
extern void func_80044B34(int, int);
extern void func_80034578(void), func_800303D8(void);
extern void func_80040970(void);
extern byte *field_800AF340[];
void func_8004078C(void)
{
    int result = 0x4000;
    int i, j;
    Controller *saved;
    func_80032880(g_current_controller->actor);
    if (!func_800400E4()) func_80064D08(0x164, 5, 0, func_80064FA4());
    func_8002FE54(1, 2);
    func_80031070(5);
    controller_clone_alloc(0x800, func_80040970)->field680 = (u32)g_current_controller;
    controller_wait(2);
    gameplay_sfx_wrapper(0x153, 0, func_80064FA4());
    saved = g_current_controller;
    g_current_controller = saved->field648->field4;
    func_8002FE54(1, 3);
    g_current_controller = saved;
    for (i = 0; i < 20; i++) {
        func_80044B34(0x5C00, 0);
        for (j = 0; j < 2; j++) {
            if (result == 0x4000)
                result = (u16)func_8002BA04(*(int *)(field_800AF340[g_current_controller->actor->field78] + 0x38), 0);
            if (result == 0x8000) break;
            controller_wait(1);
        }
        if (result == 0x8000) break;
    }
    if (result == 0x8000) {
        for (i = 0; i < 6; i++) {
            func_80044B34(0x5C00, 0);
            controller_wait(4);
        }
    }
    func_80034578();
    func_80030378(0x43);
    func_800303D8();
    func_80031070(5);
}
