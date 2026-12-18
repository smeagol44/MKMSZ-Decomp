#include "actors.h"
Controller *controller_clone_alloc(int type, Process entry);
void controller_wait(int ticks);
byte *func_8002FE54(u16 bank, short index);
void func_80030FB0(u16 words, short index);
void func_80031070(u16 ticks);
extern void func_800303D8(void);
extern void func_8003DB74(void);

void func_8003DA84(void)
{
    func_8002FE54(1, 6);
    func_80031070(5);
    g_current_controller->arg0 = (int)g_current_controller;
    g_current_controller->records = 0;
    controller_clone_alloc(0x800, func_8003DB74);
    func_8002FE54(1, 6);
    func_800303D8();
    func_80031070(4);
    func_80030FB0(8, 6);
    controller_wait(0x1E);
    if ((int)g_current_controller->records == 1) {
        g_current_controller->arg0 = (int)g_current_controller;
        g_current_controller->records = 0;
        controller_clone_alloc(0x800, func_8003DB74);
        controller_wait(0x28);
        if ((int)g_current_controller->records == 1) {
            g_current_controller->arg0 = (int)g_current_controller;
            controller_clone_alloc(0x800, func_8003DB74);
            controller_wait(0x3C);
        }
    } else {
        controller_wait(0xF);
    }
}
