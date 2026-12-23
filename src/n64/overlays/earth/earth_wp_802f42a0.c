#include "stage_storage.h"
#include "action_calls.h"
typedef struct {
    int x, y;
    byte pad8[0xB0];
} Room;
extern Room *scene_floors;
extern int field_8009A8E4;
extern int field_80111E18[];
extern int field_80111E44[];
extern int field_80111E48[];
extern int D_802F5E30;
extern int D_802F5E34;
extern void fighter_land_vertical_jump(void);
extern void earth_run_pillar(void);
extern byte D_802F5BBC[];

void earth_reposition_from_floor_24(void)
{
    int d;
    while (player_actor->y < D_802F5E34 + 100000) {
        d = ((int)player_actor->velocity_x >> 7) + ((int)player_actor->velocity_x >> 8);
        if ((d > 0 && player_actor->x + d > D_802F5E30) || (d < 0 && player_actor->x + d < D_802F5E30)) {
            player_actor->x = D_802F5E30;
            player_actor->velocity_x = 0;
        }
        animation_rate_advance();
        controller_wait(1);
    }
    field_80111E18[0] = 1;
    field_80111E44[0] = player_actor->previous_x = player_actor->x = field_80111E10[0] = field_80111E14 = -0x1F8000;
    field_80111E48[0] = field_80111E1C = field_80111E20 = (scene_floors[20].y << 8) - field_8009A8E4;
    player_actor->y = player_actor->previous_y = -100000;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(player_actor, 0xD, 0xD, 0xD, 1, -1);
    fighter_land_vertical_jump();
    g_current_controller->args[6] = (u32)D_802F5BBC;
    controller_clone_alloc(0x15, earth_run_pillar);
    action_exit(player_actor);
}
