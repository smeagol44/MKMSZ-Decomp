#include "scene_trigger.h"
extern Trigger *scene_trigger;
void trigger_set_window_max_x(int index)
{
    unsigned x = scene_trigger[index].x;
    trigger_window.x_mode = 1;
    trigger_window.max_x = x << 8;
}
