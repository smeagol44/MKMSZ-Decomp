#include "action_calls.h"
#include "restart.h"

extern int *field_800AF340[];
extern u16 field_802ECD88;
extern void func_80003E68(void);
extern u16 func_8002BA04(int a, u16 b);
extern void func_800303D8(void);
extern void func_80045EFC(void);
extern void func_8004611C(void);
extern void func_8004621C(void);
extern void func_80064C18(int slot, int arg, int value);
extern void func_80064D78(int slot);

void func_80046318(void)
{
    int hit = 0x4000;
    int pulse = 0;
    int tick = 0;
    Actor *actor = g_current_controller->actor;

    func_80032880(actor);
    func_8002FE54(1, 8);
    func_80031070(4);
    func_80064C18(0x1C9, 0, func_80064FA4());
    do {
        if (++pulse == 4) {
            controller_clone_alloc(0x800, func_8004621C);
            pulse = 0;
        }
        controller_wait(1);
        if (hit == 0x4000)
            hit = func_8002BA04(field_800AF340[actor->field78][0x17], 0);
        if (hit == 0x8000 && field_802ECD88 == 0) {
            g_player_controller->field680 = (u32)g_current_controller;
            func_8002E078((int)func_80045EFC, g_player_controller);
            break;
        }
    } while (++tick < 30);

    animation_rate_init(3);
    pulse = 0;
    tick = 0;
    do {
        if (++pulse == 3) {
            controller_clone_alloc(0x800, func_8004611C);
            pulse = 0;
        }
        if (hit == 0x4000) {
            hit = func_8002BA04(field_800AF340[actor->field78][0x17], 0);
            if (hit == 0x8000 && field_802ECD88 == 0) {
                g_player_controller->field680 = (u32)g_current_controller;
                func_8002E078((int)func_80045EFC, g_player_controller);
            }
        }
        animation_rate_advance();
        controller_wait(1);
    } while (++tick < 20);

    controller_wait(34);
    func_80064D78(0x1C9);
    func_80030378(0x49);
    func_800303D8();
    func_80031070(4);
    if (hit == 0x8000 && field_802ECD88 == 0) {
        RESUME_WITH_TARGET(func_80003E68);
    }
}
