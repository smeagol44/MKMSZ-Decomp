#include "scene_trigger.h"
extern Trigger *scene_trigger;
extern short field_800C2450;
void trigger_lock_window_x(int index)
{
    unsigned x = scene_trigger[index].x;
    field_800C2450 = 1;
    trigger_window.x_mode = 1;
    trigger_window.min_x = trigger_window.max_x = x << 8;
}
