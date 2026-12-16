#include "actors.h"
typedef struct Trigger { int x, y, pad8, w, h, flag; char pad18[0x24]; } Trigger;
extern Trigger *scene_trigger;
extern int actor_bottom_fixed(Actor *a);
int func_802EF5E4(int id) {
    int result = 0;
    if (scene_trigger[id].flag
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 <= scene_trigger[id].y
        && (actor_bottom_fixed(player_actor) >> 8) - 0xD8 >= scene_trigger[id].y - scene_trigger[id].h
        && (player_actor->x >> 8) >= scene_trigger[id].x - (scene_trigger[id].w >> 1))
        result = (player_actor->x >> 8) <= scene_trigger[id].x + (scene_trigger[id].w >> 1);
    return result;
}
