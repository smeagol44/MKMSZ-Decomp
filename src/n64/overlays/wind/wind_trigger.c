#include "frame_camera.h"
#include "trigger_switch.h"


/* Wind call at 802EE96C in wind_c.c. The next entry is cloned at 802ED320. */
void wind_apply_window_trigger(Trigger *trigger)
{
    switch (TRIGGER_SUBTYPE(trigger->flags)) {
    case 0:
        field_8009A914 = 0;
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
        field_8009A914 = 1;
        break;
    case 4:
        field_8009FBF8 = 1;
        field_8009FBF4 = trigger->field1C;
        field_8009FBFC = trigger->field20;
        break;
    case 5:
        trigger_window.max_x = (u32)trigger->x << 8;
        trigger_window.x_mode = 1;
        trigger_window.field20 = trigger->field1C;
        trigger_window.field24 = trigger->field20;
        break;
    case 6:
        trigger_window.min_x = (u32)trigger->x << 8;
        trigger_window.x_mode = 1;
        trigger_window.field20 = trigger->field1C;
        trigger_window.field24 = trigger->field20;
        break;
    case 7:
        trigger_window.max_y = ((u32)trigger->y - trigger->height) << 8;
        trigger_window.min_y = 0x90000000;
        trigger_window.y_mode = 1;
        trigger_window.field20 = trigger->field1C;
        trigger_window.field24 = trigger->field20;
        break;
    case 8:
        trigger_window.max_y = (u32)trigger->y << 8;
        trigger_window.min_y = 0x90000000;
        trigger_window.y_mode = 1;
        trigger_window.field20 = trigger->field1C;
        trigger_window.field24 = trigger->field20;
        break;
    case 9:
        field_8009FC08 = 1;
        field_8009FC04 = trigger->field1C;
        field_8009FC0C = trigger->field20;
        break;
    case 10:
        if ((trigger->field1C - view_scale < 0 ? view_scale - trigger->field1C : trigger->field1C - view_scale) > 16) {
            field_8009FC08 = 1;
            field_8009FC10 = field_8009FC04 = trigger->field1C;
            field_8009FC0C = trigger->field20;
        }
        break;
    case 11:
        trigger_window.max_x = ((u32)trigger->x + (trigger->width >> 1)) << 8;
        trigger_window.x_mode = 1;
        trigger_window.field20 = trigger->field1C;
        trigger_window.field24 = trigger->field20;
        break;
    case 12:
        trigger_window.min_x = ((u32)trigger->x - (trigger->width >> 1)) << 8;
        trigger_window.x_mode = 1;
        trigger_window.field20 = trigger->field1C;
        trigger_window.field24 = trigger->field20;
        break;
    case 14:
        /* The conditional adjustment really is followed by a zero store. */
        if (field_80111DF0.bias_x < -8)
            field_80111DF0.bias_x += 8;
        else if (field_80111DF0.bias_x > 8)
            field_80111DF0.bias_x -= 8;
        field_80111DF0.bias_x = 0;
        if ((field_80111DF0.width -= 8) < 0)
            field_80111DF0.width = 0;
        break;
    case 15:
        trigger_window.max_y = ((u32)field_800C2568[trigger->field1C].field4 - trigger->field20) << 8;
        trigger_window.min_y = ((u32)field_800C2568[trigger->field1C].field4 - trigger->field20) << 8;
        trigger_window.y_mode = 1;
        trigger_window.field20 = trigger->field34;
        trigger_window.field24 = trigger->field38;
        break;
    }
}
