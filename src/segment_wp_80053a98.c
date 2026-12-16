#include "actors.h"
#include "restart.h"
extern void func_80032D28(void);
extern int func_80034A20(void);
extern int func_80055FBC(void);
extern void func_80007B0C(void);
extern void func_80028F3C(void);

void func_80053A98(void)
{
    Controller *c;
    g_current_controller->field6CC = 0;
    g_current_controller->field6CA = 0;
    *(short *)g_current_controller->pad6C6 = 0;
    func_80032D28();
    if ((u16)func_80055FBC() == 0x4000) {
        RESUME_WITH_TARGET(func_80007B0C);
        return;
    }
    if ((u16)func_80034A20() == 0x8000) {
        c = g_current_controller;
        c->request = 0x14;
        if ((u32)(c->type - 2) < 2)
            saved_entries[saved_entry_count++] = c->saved_entry;
    } else {
        c = g_current_controller;
        c->request = 0x15;
        if ((u32)(c->type - 2) < 2)
            saved_entries[saved_entry_count++] = c->saved_entry;
    }
    {
        byte *stack;
        stack = (byte *)g_current_controller + 0x620;
        g_current_controller->saved_entry = func_80028F3C;
        g_current_controller->sp = stack;
        g_current_controller->saved = stack;
        g_current_controller->entry = func_80028F3C;
        func_8007CB84(&g_current_controller->entry, func_80028F3C);
    }
}
