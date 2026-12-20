#include "action_calls.h"
extern void func_80032734(Controller *, Actor *, int);
extern void func_80053028(int, int, int, int);
extern void func_80061FB0(void);
extern int func_80031DDC(Controller *);
#define ABS(x) ((x) < 0 ? -(x) : (x))

void func_8005938C(void)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->stream = (byte *)func_80031DDC(g_current_controller);
    g_current_controller->args[6] = actor->x;
    g_current_controller->args[7] = actor->y;
    g_current_controller->arg0 = actor->z;
    func_80061FB0();
    func_80053028(0, 0, 0, 0);
    func_80032734(g_current_controller, actor, 0x4F333);
    animation_select_stream(0, 0x1C);
    animation_advance((byte *)actor);
    controller_wait(2);
    animation_advance((byte *)actor);
    controller_wait(6);
    g_current_controller->args[6] = 10;
    do {
        controller_wait(1);
        {
            int speed = actor->field14;
            func_80032734(g_current_controller, actor, ABS(speed) - (ABS(speed) >> 6));
        }
    } while (--g_current_controller->args[6]);
    func_800328FC(actor);
}
