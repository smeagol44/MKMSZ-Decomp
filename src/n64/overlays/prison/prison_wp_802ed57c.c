#include "action_calls.h"
#include "scene_trigger.h"
extern Trigger *scene_trigger;
extern volatile byte D_800C2476;
extern volatile byte D_800C2477;

void prison_toggle_window_triggers(void)
{
    volatile byte *p = &D_800C2476;
    byte a = *p;
    byte b = D_800C2477;
    volatile Trigger *triggers = scene_trigger;
    int was_active_18, was_active_19;
    *p = a ^ 1;
    D_800C2477 = b ^ 1;
    was_active_18 = triggers[18].active;
    was_active_19 = triggers[19].active;
    triggers[18].active = was_active_18 ^ 1;
    /* Only the first trigger store is volatile in this reconstruction. */
    ((Trigger *)triggers)[19].active = was_active_19 ^ 1;
}
