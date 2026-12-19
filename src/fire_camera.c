#include "trigger_switch.h"
#include "action_calls.h"

extern int field_8009FBF0, field_800EEC1C;

void func_802F0F58(void)
{
    int scale, flag, left, right, limit, first, second, count;
    Controller *c;
    int enabled;

    scale = view_scale;
    flag = field_8009FBF0;
    first = trigger_window.field10;
    second = trigger_window.field1C;
    limit = trigger_window.field0;
    left = trigger_window.field8;
    right = trigger_window.fieldC;
    count = g_current_controller->arg0;

    enabled = 1;
    do {
        c = g_current_controller;
        if (c->args[1])
            view_scale = 750;
        trigger_window.field10 = enabled;
        trigger_window.field1C = enabled;
        /* The launchers put a coordinate word in controller +0x6F8. */
        trigger_window.field8 = trigger_window.fieldC = (int)c->records;
        trigger_window.field14 = trigger_window.field18 = c->args[0];
        field_8009FBF0 = 0;
        field_800EEC1C = enabled;
        trigger_window.field0 = 0x400;
        controller_wait(2);
    } while (count-- > 0);
    field_8009FBF0 = flag;
    trigger_window.field10 = first;
    trigger_window.field1C = second;
    trigger_window.field0 = limit;
    trigger_window.field8 = left;
    trigger_window.fieldC = right;
    field_800EEC1C = 0;
    view_scale = scale;
    func_80028564();
}
