#include "actors.h"
#include "scene_trigger.h"
extern Trigger *scene_trigger;
extern int actor_bottom_fixed(Actor *a);

int temple_player_overlaps_trigger(int id)
{
    int result = 0;
    if (scene_trigger[id].active
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 <= scene_trigger[id].y
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 >= scene_trigger[id].y - scene_trigger[id].height
        && (player_actor->x >> 8) >= scene_trigger[id].x - (scene_trigger[id].width >> 1))
        result = (player_actor->x >> 8) <= scene_trigger[id].x + (scene_trigger[id].width >> 1);
    return result;
}
