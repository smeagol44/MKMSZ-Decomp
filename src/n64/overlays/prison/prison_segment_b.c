#include "action_calls.h"
#include "scene_trigger.h"
extern Trigger *scene_trigger;

void prison_toggle_zoom_triggers(void)
{
    scene_trigger[21].active ^= 1;
    scene_trigger[22].active ^= 1;
}
