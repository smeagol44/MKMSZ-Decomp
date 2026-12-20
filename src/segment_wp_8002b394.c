#include "actors.h"

extern void actor_set_input_map(Actor *, int);
extern void actor_clear_motion(Actor *);
extern byte *animation_select_stream(u16, short);
extern void animation_seek_before_terminator(void);
extern int func_80031DDC(Controller *);
extern void func_800328FC(Actor *);
extern void func_80032B48(void);
extern void func_80064B00(int, int, int, int);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void func_8002B574(void);
extern byte field_8009F988[];
extern byte D_8009F9A0[];
extern short D_800C11A8;

void func_8002B394(u16 front, u16 back, int speed, int alt)
{
    Actor *actor;
    u16 duration;
    g_current_controller->args[3] = (u32)g_current_controller->stream;
    actor = g_current_controller->actor;
    animation_select_stream(0, 0x2B);
    g_current_controller->args[5] = (u32)g_current_controller->stream;
    animation_seek_before_terminator();
    if (!(g_current_controller->args[3] < g_current_controller->args[5])
        && g_current_controller->args[3] < (u32)g_current_controller->stream && D_800C11A8)
        speed = alt;
    duration = front;
    gameplay_sfx_wrapper(0x13, 0, func_80064FA4());
    func_80064B00(8, 0, func_80064FA4(), g_current_controller->actor->field78);
    if (!(actor->render & 0x10)) duration = back;
    actor_clear_motion(actor);
    actor_set_input_map(g_current_controller->actor, (int)field_8009F988);
    if (g_current_controller->action != 0x30D)
        actor_set_input_map(g_current_controller->actor, (int)D_8009F9A0);
    g_current_controller->action = 0x308;
    if ((func_80031DDC(g_current_controller) & 0xFFFF) == 0x8000) speed = -speed;
    g_current_controller->args[4] = (u32)func_8002B574;
    g_current_controller->args[7] = 5;
    actor_run_airborne_motion(actor, speed, -0xB47AE, 0x7851, 2, duration);
    func_80032B48();
    func_800328FC(actor);
}
