#include "trigger_switch.h"
#include "action_calls.h"

extern int field_8009FBF0, field_800EEC1C;

void fire_hold_camera_window(void)
{
    int saved_scale, saved_flag, saved_min_x, saved_max_x;
    int saved_window_word, saved_x_mode, saved_y_mode, remaining;
    Controller *controller;
    int enabled;

    saved_scale = view_scale;
    saved_flag = field_8009FBF0;
    saved_x_mode = trigger_window.x_mode;
    saved_y_mode = trigger_window.y_mode;
    saved_window_word = trigger_window.field0;
    saved_min_x = trigger_window.min_x;
    saved_max_x = trigger_window.max_x;
    remaining = g_current_controller->arg0;

    enabled = 1;
    do {
        controller = g_current_controller;
        if (controller->args[1])
            view_scale = 750;
        trigger_window.x_mode = enabled;
        trigger_window.y_mode = enabled;
        /* The launchers put a coordinate word in controller +0x6F8. */
        trigger_window.min_x = trigger_window.max_x = (int)controller->records;
        trigger_window.min_y = trigger_window.max_y = controller->args[0];
        field_8009FBF0 = 0;
        field_800EEC1C = enabled;
        trigger_window.field0 = 0x400;
        controller_wait(2);
    } while (remaining-- > 0);
    /* Restore the modes and horizontal bounds. This process does not restore the Y bounds. */
    field_8009FBF0 = saved_flag;
    trigger_window.x_mode = saved_x_mode;
    trigger_window.y_mode = saved_y_mode;
    trigger_window.field0 = saved_window_word;
    trigger_window.min_x = saved_min_x;
    trigger_window.max_x = saved_max_x;
    field_800EEC1C = 0;
    view_scale = saved_scale;
    controller_exit_current();
}
