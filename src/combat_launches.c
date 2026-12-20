#include "action_calls.h"
extern void func_80032734(Controller *, Actor *, int), func_800525E4(void), func_80052D30(void);
extern void func_80053028(int, int, int, int), func_8005ED88(void);
extern void func_8005792C(void), func_800579D4(void);
extern int func_80031DDC(Controller *);
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Two launches that differ only in the initial speed. The speed decays by
 * one sixteenth of its magnitude for four ticks. */
void func_80052064(void)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->field6CA++;
    func_80053028(0, (int)func_800525E4, 1, (int)func_80052D30);
    gameplay_sfx_wrapper(func_80016008(500) == 0x8000 ? 0x32 : 0x33, 0, func_80064FA4());
    if (g_current_controller != g_player_controller)
        func_8005792C();
    else
        func_800579D4();
    g_current_controller->stream = (byte *)func_80031DDC(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, func_8005ED88);
    func_80053028(0, (int)func_800533C8, 1, 0);
    g_current_controller->action = 0;
    func_80032734(g_current_controller, actor, 0x48000);
    animation_select_stream(0, 0x1C);
    animation_advance((byte *)actor);
    controller_wait(2);
    animation_advance((byte *)actor);
    controller_wait(4);
    g_current_controller->args[6] = 4;
    do {
        controller_wait(1);
        {
            int speed = actor->field14;
            func_80032734(g_current_controller, actor,
                          ABS(speed) - (ABS((int)actor->field14) >> 4));
        }
    } while (--g_current_controller->args[6]);
    actor_clear_motion(actor);
    g_current_controller->action = 0;
    animation_select_stream(0, 0x1C);
    g_current_controller->stream += 4;
    animation_play_phase(4);
    func_800328FC(actor);
}

void func_80052278(void)
{
    Actor *actor = g_current_controller->actor;
    g_current_controller->field6CA++;
    func_80053028(0, (int)func_800525E4, 1, (int)func_80052D30);
    gameplay_sfx_wrapper(func_80016008(500) == 0x8000 ? 0x32 : 0x33, 0, func_80064FA4());
    if (g_current_controller != g_player_controller)
        func_8005792C();
    else
        func_800579D4();
    g_current_controller->stream = (byte *)func_80031DDC(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, func_8005ED88);
    func_80053028(0, (int)func_800533C8, 1, 0);
    g_current_controller->action = 0;
    func_80032734(g_current_controller, actor, 0xACCCC);
    animation_select_stream(0, 0x1C);
    animation_advance((byte *)actor);
    controller_wait(2);
    animation_advance((byte *)actor);
    controller_wait(4);
    g_current_controller->args[6] = 4;
    do {
        controller_wait(1);
        {
            int speed = actor->field14;
            func_80032734(g_current_controller, actor,
                          ABS(speed) - (ABS((int)actor->field14) >> 4));
        }
    } while (--g_current_controller->args[6]);
    actor_clear_motion(actor);
    g_current_controller->action = 0;
    animation_select_stream(0, 0x1C);
    g_current_controller->stream += 4;
    animation_play_phase(4);
    func_800328FC(actor);
}
