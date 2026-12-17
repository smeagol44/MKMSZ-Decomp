/* Research only. Clone allocation failure is unresolved. */
#include "action_calls.h"
extern int *field_800AF340[];
extern int func_80015F80(unsigned int n);
extern u16 func_8002BA04(int a, u16 b);
extern void func_800303D8(void);
extern void func_80044B34(int dx, int dy);
extern void func_80047AD0(void);
extern void func_80047BC8(void);
extern void func_80047D20(void);
extern void func_80064C18(int slot, int arg, int value);

void func_80047E10(void)
{
    Actor *other;
    Actor *actor;
    Controller *parent;
    Controller *controller;
    int skipFirst;
    int tick;
    int phase;
    int dy;
    int dx;
    int index;

    actor = g_current_controller->actor;
    tick = 0;
    actor_clear_motion(actor);
    g_current_controller->action = 0x21;
    skipFirst = func_80015F80(0x3E8U) < 0x1F4U;
    func_8002FE54(1U, 3);
    do {
        animation_advance((byte *) actor);
        controller_wait(3);
        tick += 1;
    } while (tick < 3);
    animation_advance((byte *) actor);
    phase = 0;
    do {
        if (phase == 0) {
            dx = 0x3200;
            dy = 0x9000;
            index = 0x11;
        }
        if (phase == 1) {
            dx = 0x5000;
            dy = 0x6400;
            index = 0x13;
        }
        if (phase == 2) {
            dx = 0x5A00;
            dy = 0x3A00;
            index = 0x15;
        }
        if (((phase == 0) & (skipFirst == 1)) || ((phase == 2) & (skipFirst == 0))) {
            animation_advance((byte *) actor);
            controller_wait(3);
        } else {
            tick = 0;
            func_80064C18(0x1E7, 0, (int) func_80064FA4());
            controller = controller_clone_alloc(0x800, func_80047AD0);
            parent = g_current_controller;
            *(int *)&controller->field684 = dx;
            *(int *)controller->pad688 = dy;
            controller->field680 = (u32) parent;
            controller_wait(2);
            controller = g_current_controller;
            other = controller->field648;
            g_current_controller = other->field4;
            func_8002FE54(1U, 4);
            g_current_controller = controller;
            do {
                func_80044B34(dx, dy);
                controller_wait(1);
                tick += 1;
            } while (tick < 3);
            func_80044B34(dx, dy);
            controller_wait(2);
            func_80044B34(dx, dy);
            controller_wait(2);
            if ((func_8002BA04(field_800AF340[g_current_controller->actor->field78][index], 0U) & 0xFFFF) == 0x8000) {
                g_current_controller->field648 = 0;
                install_action(other->field4, func_80047BC8);
            } else {
                func_80044B34(dx, dy);
                controller_wait(2);
                if ((func_8002BA04(field_800AF340[g_current_controller->actor->field78][index + 1], 0U) & 0xFFFF) == 0x8000) {
                    g_current_controller->field648 = 0;
                    install_action(other->field4, func_80047BC8);
                } else {
                    g_current_controller->field648 = 0;
                    install_action(other->field4, func_80047D20);
                }
            }
        }
        controller_wait(4);
        phase += 1;
        func_800303D8();
        animation_advance((byte *) actor);
    } while (phase < 3);
    g_current_controller->action = 0;
    controller_wait(2);
    func_80030378(0x44);
    func_800303D8();
    func_800303D8();
    func_80031070(4U);
    func_8002FE54(0U, 0);
}
