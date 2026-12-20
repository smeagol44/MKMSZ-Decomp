#include "action_calls.h"
extern int func_80015FD8(int limit);
extern int func_80065200(int);
extern void func_8005EF5C(int, byte *, int, int, int, int);
extern byte *pickup_resources;
extern int D_802F2204;

void func_802F0D08(void)
{
    int x;
    g_current_controller->actor = 0;
    gameplay_sfx_wrapper(0x145, 0, (signed char)func_80065200(player_actor->x));
    func_8005EF5C(3, pickup_resources + 0x42D0, player_actor->x + ((player_actor->render & 0x10) ? -0x1E00 : 0x1E00),
                  D_802F2204 - 0x6C00, 0, 0);
    if (!g_current_controller->actor)
        controller_exit_current();
    g_current_controller->actor->field14 = func_80015FD8(0x12000);
    g_current_controller->actor->phase = -0x32000;
    controller_wait(4);
    controller_exit_current();
}
