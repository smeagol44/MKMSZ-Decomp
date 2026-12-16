#include "action_calls.h"
extern short g_stage_selector;
extern void func_802ED57C(void);
extern void func_8006F9EC(void);

void func_802ED5C8(void)
{
    while (!(player_actor->x > 0x8C7BFF && player_actor->y < -0x2CFF)) {
        if (g_stage_selector == 9)
            break;
        controller_wait(4);
    }
    func_802ED57C();
    controller_clone_alloc(0x15, func_8006F9EC);
    func_80028564();
}
