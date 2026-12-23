#include "actors.h"
typedef struct {
    int x, y;
    byte pad8[0xB0];
} Room;
extern Room *scene_floors;
extern short D_802F597C[];

int earth_find_near_collapsing_floor(void)
{
    int best = 0;
    int limit = 0x24A;
    int i, d;
    for (i = 0; D_802F597C[i] != 0; i++) {
        d = (player_actor->x >> 8) - scene_floors[D_802F597C[i]].x;
        if (d < 0)
            d = scene_floors[D_802F597C[i]].x - (player_actor->x >> 8);
        if (d < limit &&
            (((player_actor->y >> 8) - scene_floors[D_802F597C[i]].y) < 0
                 ? (scene_floors[D_802F597C[i]].y - (player_actor->y >> 8))
                 : ((player_actor->y >> 8) - scene_floors[D_802F597C[i]].y)) < 200) {
            best = D_802F597C[i];
            limit = d;
        }
    }
    return best;
}
