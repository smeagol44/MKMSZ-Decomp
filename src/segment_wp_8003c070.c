#include "action_calls.h"
typedef struct {
    int field0, field4, field8, fieldC, field10, field14, field18, field1C;
} TriggerWindow;
extern TriggerWindow trigger_window;
extern int view_scale, field_8009FBF0, field_800EEC1C;
extern int D_801AE43C;
extern int D_800BF2E0;
extern void controller_remove_masked(u16, u16);
void func_8003C070(void)
{
    Controller *c = g_current_controller;
    int count = c->arg0;
    Actor *target = (Actor *)c->records;
    int lo = c->args[0];
    int hi = c->args[1];
    int saved_scale = view_scale;
    int saved = field_8009FBF0;
    int v;
    controller_remove_masked(0x1E, 0xFFFF);
    trigger_window.field0 = 0;
    trigger_window.field4 = 0x80;
    do {
        trigger_window.field10 = 1;
        trigger_window.field1C = 1;
        field_8009FBF0 = 0;
        field_800EEC1C = 1;
        v = target->x;
        if (v < lo) v = lo;
        else if (v > hi) v = hi;
        trigger_window.field8 = trigger_window.fieldC = v;
        D_801AE43C = v;
        D_800BF2E0 = v;
        controller_wait(2);
    } while (count-- > 0);
    field_8009FBF0 = saved;
    trigger_window.field10 = 0;
    trigger_window.field1C = 0;
    field_800EEC1C = 0;
    view_scale = saved_scale;
    controller_exit_current();
}
