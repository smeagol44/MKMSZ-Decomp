#include "actors.h"
#include "scene_trigger.h"
extern Trigger *scene_trigger;
extern int actor_bottom_fixed(Actor *a);

/* Fixed-index variant of the bottom-offset test at Temple 802EF5E4. */
int temple_player_overlaps_trigger_13(void)
{
    int result = 0;
    if (scene_trigger[13].active
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 <= scene_trigger[13].y
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 >= scene_trigger[13].y - scene_trigger[13].height
        && (player_actor->x >> 8) >= scene_trigger[13].x - (scene_trigger[13].width >> 1))
        result = (player_actor->x >> 8) <= scene_trigger[13].x + (scene_trigger[13].width >> 1);
    return result;
}
