#include "action_calls.h"
typedef struct {
    int field0, field4;
    byte pad8[0xB0];
} Record;
extern Record *field_800C2568;
extern int func_8004B71C(int, int, int);
extern int D_802909E8, D_802C0FF4, D_800C244C, D_802E8224, D_802909F0;
extern void model_run_xz_quads(void), model_run_xy_quads(void);

void func_80044964(int a, int b, int d, int e, int f)
{
    int x = g_current_controller->arg0;
    int y = *(int *)&g_current_controller->records;
    int z = g_current_controller->args[0];
    short idx = func_8004B71C(0, x >> 8, y >> 8);
    if (idx != -1) {
        D_802C0FF4 = 4;
        D_800C244C = -8;
        D_802909E8 = e;
        D_802E8224 = 6;
        D_802909F0 = 0x18;
        g_current_controller->arg0 = x;
        *(int *)&g_current_controller->records = field_800C2568[idx].field4 << 8;
        g_current_controller->args[0] = z;
        g_current_controller->args[2] = a;
        g_current_controller->args[3] = b;
        g_current_controller->args[4] = d;
        controller_clone_alloc(0x15, model_run_xz_quads);
    }
    controller_wait(1);
    D_802C0FF4 = 2;
    D_800C244C = -1;
    D_802909E8 = e;
    D_802E8224 = f;
    g_current_controller->arg0 = x;
    *(int *)&g_current_controller->records = y;
    g_current_controller->args[0] = z;
    g_current_controller->args[2] = a;
    g_current_controller->args[3] = b;
    g_current_controller->args[4] = d;
    controller_clone_alloc(0x15, model_run_xy_quads);
}
