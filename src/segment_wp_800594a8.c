#include "action_calls.h"
extern void func_80053028(int, int, int, int);
extern void func_80064B98(int, int, int, int, int);
extern void func_800556A4(void), animation_seek_before_terminator(void), func_8005ED88(void);
extern int func_80031DDC(Controller *);
extern int func_8004B71C(int, int, int);
typedef struct {
    int field0;
    int field4;
    byte pad8[0xB0];
} Region;
extern Region *field_800C2568;
void func_800594A8(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *other = g_current_controller->field640;
    int y = func_8004B71C(0x30, actor->x >> 8, actor->y >> 8);
    y = field_800C2568[y].field4 << 8;
    g_current_controller->stream = (byte *)func_80031DDC(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, func_8005ED88);
    func_800556A4();
    func_80064B98(13, 3, 0, func_80064FA4(), g_current_controller->field63C->field78);
    func_80064B98(6, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80053028(0, 0, 0, 0);
    actor->y = y;
    animation_select_stream(0, 0x20);
    animation_seek_before_terminator();
    animation_advance((byte *)actor);
    controller_wait(1);
    do {
        g_current_controller->actor->x = other->actor->x;
        controller_wait(1);
    } while (g_current_controller->field640->action == 0x11A);
    func_800328FC(actor);
}
