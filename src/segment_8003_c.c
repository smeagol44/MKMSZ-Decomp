#include "action_calls.h"
#include "action_view.h"
extern void actor_flip_facing(byte *actor);
extern int func_8002BA04(int, int);
extern void func_80030F10(u16 words, short index);
extern void func_80030FB0(u16 words, short index);
extern int func_800343E8(void);
extern void func_8003DE58(void);
extern void func_8003E0DC(void);

void func_8003D908(void)
{
    int temp_v1;

    g_current_controller->actor->x = g_player_controller->actor->x;
    func_8003DE58();
    gameplay_sfx_wrapper(0xF7, 0, (int) func_80064FA4());
    func_8002FE54(1U, 1);
    func_80031070(2U);
    func_8002BA04(field_800AF340[g_current_controller->actor->field78]->field4C, 0);
    func_80030FB0(6U, 1);
    g_current_controller->args[4] = 0;
    func_800321D0(g_current_controller->actor, 0, -0x70000, 0x7851, 4, -1);
    temp_v1 = difficulty + g_current_controller->field6D0;
    if ((temp_v1 >= 4) && ((temp_v1 >= 7) || (func_80016008(0x1F4) != 0x4000)) && (func_80016008(0x2BC) != 0x4000)) {
        if ((func_800343E8() & 0xFFFF) == 0x4000) {
            actor_flip_facing((byte *) g_current_controller->actor);
        }
        func_80030F10(2U, 0);
        controller_wait(4);
        func_8003E0DC();
    }
}
