#include "actors.h"
typedef struct {
    int x, y;
    byte pad8[8];
    short left;
    byte pad12[6];
    short right;
    byte pad1A[0x9E];
} Room;
extern Room *scene_floors;
extern int floor_fall_x;
extern byte input_map_empty[];
extern void actor_set_input_map(Actor *, int);

void earth_player_guide_floor_51(void)
{
    int left = scene_floors[51].x + scene_floors[51].left;
    int right = scene_floors[51].x + scene_floors[51].right;
    if (scene_floors[51].y < player_actor->y >> 8)
        floor_fall_x = 0;
    if (player_actor->y >= scene_floors[51].y + 100000)
        g_player_controller->airborne_ticks = 0;
    if (player_actor->y >= scene_floors[51].y + 30000) {
        actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
        if (actor_left_fixed(player_actor) >> 8 < left) {
            if ((int)player_actor->velocity_x <= 0xBB300)
                player_actor->velocity_x = 0xBB300;
        } else if (actor_right_fixed(player_actor) >> 8 > right) {
            if ((int)player_actor->velocity_x >= -0xBB300)
                player_actor->velocity_x = -0xBB300;
        } else
            player_actor->velocity_x = 0;
    }
}
