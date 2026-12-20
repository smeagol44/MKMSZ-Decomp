#include "action_calls.h"
#include "scene_trigger.h"
extern Trigger *scene_trigger;
void fall_clamp_player_to_trigger(void)
{
    /* The parent skips this child for the alternate mode (-1). */
    int i = g_current_controller->args[6];
    int width = scene_trigger[i].width;
    int left = (scene_trigger[i].x - (width >> 1)) << 8;
    int right = left + (width << 8);
    int correction;
    while (player_actor->step) {
        correction = left - actor_left_fixed(player_actor);
        if (correction > 0) player_actor->x += correction;
        correction = right - actor_right_fixed(player_actor);
        if (correction < 0) player_actor->x += correction;
        controller_wait(2);
    }
    controller_exit_current();
}
