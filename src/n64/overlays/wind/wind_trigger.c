#include "frame_camera.h"
#include "trigger_switch.h"


/* Wind call at 802EE96C in wind_c.c. The next entry is cloned at 802ED320. */
void wind_apply_window_trigger(Trigger *trigger)
{
    switch (TRIGGER_SUBTYPE(trigger->flags)) {
    case 0:
        stage_view_mode = 0;
        view_scale = 0x200;
        break;
    case 1:
        trigger_window.min_y = ((u32)trigger->y << 8) - ((u32)trigger->height << 7);
        trigger_window.max_y = 0x7FFF0000;
        trigger_window.y_mode = 1;
        break;
    case 2:
        field_802C0D60.x = trigger->x;
        field_802C0D60.width = trigger->width;
        field_802C0D60.flags = trigger->flags;
        break;
    case 3:
        stage_view_mode = 1;
        break;
    case 4:
        view_divisor_override = 1;
        view_divisor_target = trigger->arg0;
        view_divisor_duration = trigger->arg1;
        break;
    case 5:
        trigger_window.max_x = (u32)trigger->x << 8;
        trigger_window.x_mode = 1;
        trigger_window.min_angle = trigger->arg0;
        trigger_window.max_angle = trigger->arg1;
        break;
    case 6:
        trigger_window.min_x = (u32)trigger->x << 8;
        trigger_window.x_mode = 1;
        trigger_window.min_angle = trigger->arg0;
        trigger_window.max_angle = trigger->arg1;
        break;
    case 7:
        trigger_window.max_y = ((u32)trigger->y - trigger->height) << 8;
        trigger_window.min_y = 0x90000000;
        trigger_window.y_mode = 1;
        trigger_window.min_angle = trigger->arg0;
        trigger_window.max_angle = trigger->arg1;
        break;
    case 8:
        trigger_window.max_y = (u32)trigger->y << 8;
        trigger_window.min_y = 0x90000000;
        trigger_window.y_mode = 1;
        trigger_window.min_angle = trigger->arg0;
        trigger_window.max_angle = trigger->arg1;
        break;
    case 9:
        view_scale_override = 1;
        view_scale_target = trigger->arg0;
        view_scale_duration = trigger->arg1;
        break;
    case 10:
        if ((trigger->arg0 - view_scale < 0 ? view_scale - trigger->arg0 : trigger->arg0 - view_scale) > 16) {
            view_scale_override = 1;
            view_scale_default = view_scale_target = trigger->arg0;
            view_scale_duration = trigger->arg1;
        }
        break;
    case 11:
        trigger_window.max_x = ((u32)trigger->x + (trigger->width >> 1)) << 8;
        trigger_window.x_mode = 1;
        trigger_window.min_angle = trigger->arg0;
        trigger_window.max_angle = trigger->arg1;
        break;
    case 12:
        trigger_window.min_x = ((u32)trigger->x - (trigger->width >> 1)) << 8;
        trigger_window.x_mode = 1;
        trigger_window.min_angle = trigger->arg0;
        trigger_window.max_angle = trigger->arg1;
        break;
    case 14:
        /* The conditional adjustment really is followed by a zero store. */
        if (stage_camera.bias_x < -8)
            stage_camera.bias_x += 8;
        else if (stage_camera.bias_x > 8)
            stage_camera.bias_x -= 8;
        stage_camera.bias_x = 0;
        if ((stage_camera.width -= 8) < 0)
            stage_camera.width = 0;
        break;
    case 15:
        trigger_window.max_y = ((u32)scene_floors[trigger->arg0].y - trigger->arg1) << 8;
        trigger_window.min_y = ((u32)scene_floors[trigger->arg0].y - trigger->arg1) << 8;
        trigger_window.y_mode = 1;
        trigger_window.min_angle = trigger->arg6;
        trigger_window.max_angle = trigger->arg7;
        break;
    }
}
