#include "action_calls.h"
extern void animation_play_primary(u16, short), func_80053028(int, int, int, int);
extern void func_80064B98(int, int, int, int, int);
extern int func_80031DDC(Controller *), func_80034A20(void);
extern void func_800525E4(void);
extern void D_80052D54(void);
extern void D_80062010(void);

void func_8005248C(void)
{
    g_current_controller->field6CA++;
    func_80064B98(19, 2, 0, func_80064FA4(), g_current_controller->field63C->field78);
    func_80064B98(4, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80053028(0, (int)func_800525E4, 1, (int)D_80052D54);
    if (g_current_controller->actor->field78 == 11) {
        g_current_controller->stream = (byte *)func_80031DDC(g_current_controller);
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y + 0x3C00;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, D_80062010);
    }
    if ((u16)func_80034A20() == 0x8000)
        animation_play_primary(3, 7);
    else
        animation_play_primary(4, 0x1D);
    func_800328FC(g_current_controller->actor);
}
