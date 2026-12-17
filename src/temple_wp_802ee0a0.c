#include "actors.h"
extern int *scene_trigger;
extern int actor_bottom_fixed(Actor *a);
int func_802EE0A0(void) {
    int result = 0;
    if (scene_trigger[200]
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 <= scene_trigger[196]
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 >= scene_trigger[196] - scene_trigger[199]
        && (player_actor->x >> 8) >= scene_trigger[195] - (scene_trigger[198] >> 1))
        result = (player_actor->x >> 8) <= scene_trigger[195] + (scene_trigger[198] >> 1);
    return result;
}
