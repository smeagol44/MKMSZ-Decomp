#include "action_calls.h"
#include "restart.h"
extern byte field_8009F988[];
extern byte D_8009F9B8[];
extern void func_80030484(short);
extern void func_8002B2E4(void);
extern void pickup_action(void);
extern signed char D_800EED7A;
extern signed char D_802ECE28;
extern byte D_802C11B0;

void func_802EDA98(void)
{
    Actor *a = g_current_controller->actor;
    int dir = D_802ECE28;

    func_8002B05C(a, (int) field_8009F988);
    field_800BF308 = 1;
    D_802C11B0 = 1;
    actor_clear_motion(a);
    if (D_802ECE28 > 0) {
        a->field4C = 0x400;
        a->field50 = 0x32;
        a->render &= ~0x10;
    } else if (D_802ECE28 < 0) {
        a->field4C = -0x400;
        a->field50 = -0x1E;
        a->render |= 0x10;
    }
    func_8002B05C(a, (int) D_8009F9B8);
    func_8002FE54(0, 0x46);
    func_80030484(0x46);
    g_current_controller->action = 0x30F;
    controller_wait(4);
    func_80031070(4);
    animation_rate_init(4);
    while (D_800EED7A) {
        animation_rate_advance();
        controller_wait(2);
    }
    a->field50 = 0;
    a->field4C = 0;
    if (dir > 0)
        a->x += 0xC400;
    else
        a->x -= 0xC400;
    func_8002B2E4();
    field_800BF308 = 0;
    RESUME_WITH_TARGET(pickup_action);
}
