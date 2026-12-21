#include "actors.h"
#include "scene_trigger.h"
extern Trigger *scene_trigger;

int prison_player_in_trigger(int i)
{
    int result = 0;
    int x = player_actor->x >> 8;
    int y = player_actor->y >> 8;
    if (scene_trigger[i].active && scene_trigger[i].y >= y &&
        y >= scene_trigger[i].y - scene_trigger[i].height &&
        x >= scene_trigger[i].x - (scene_trigger[i].width >> 1) &&
        x <= scene_trigger[i].x + (scene_trigger[i].width >> 1))
        result = 1;
    return result;
}
