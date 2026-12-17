#include "actors.h"
extern int *scene_trigger;

int func_802F1A40(int i)
{
    int result = 0;
    int x = player_actor->x >> 8;
    int y = player_actor->y >> 8;
    if (scene_trigger[i * 15 + 5] && scene_trigger[i * 15 + 1] >= y && y >= scene_trigger[i * 15 + 1] - scene_trigger[i * 15 + 4]
        && x >= scene_trigger[i * 15] - (scene_trigger[i * 15 + 3] >> 1) && x <= scene_trigger[i * 15] + (scene_trigger[i * 15 + 3] >> 1))
        result = 1;
    return result;
}
