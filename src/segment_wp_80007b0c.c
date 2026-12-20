#include "actors.h"
#include "restart.h"
extern void animation_select_stream(int, short);
extern int func_80034A20(void);
extern int animation_advance(byte *);
extern void controller_wait(int);
extern void func_80008B48(void);
extern void func_8000B830(void);
extern void func_800062C0(void);
void func_80007B0C(void)
{
    g_current_controller->saved_entry = (Process)func_80007B0C;
    g_current_controller->action = 0;
    if ((func_80034A20() & 0xFFFF) == 0x4000) animation_select_stream(0, 12);
    else animation_select_stream(0, 6);
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    g_current_controller->stream += 4;
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    func_80008B48();
    g_current_controller->stream = (byte *)g_current_controller->args[6];
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    if ((func_80034A20() & 0xFFFF) == 0x8000) RESUME((Process)func_800062C0);
    func_8000B830();
}
