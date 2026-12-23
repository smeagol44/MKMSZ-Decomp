#include "action_calls.h"
#include "scene_trigger.h"

typedef struct {
    int x, y;
    byte pad8[8];
    short left;
    byte pad12[6];
    short right;
    byte pad1A[0x9E];
} Room;
extern Room *scene_floors;
extern int field_8009A8E4, field_802F5E2C, D_802F5E30, D_802F5E34;
extern short field_8009FBE8, D_802F597C[];
extern byte field_8009F988[], field_801AE580[], field_802F5E20[];
struct Img;
extern void index_texture_frames(struct Img **);
extern void queue_texture_frame(byte *), camera_shake_single_tick(void);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_world_x(int);
extern int earth_find_near_collapsing_floor(void);
extern void earth_reposition_from_floor_pair(void), earth_reposition_and_restart_platforms(void), earth_reposition_from_floor_24(void), earth_player_floor_drop(void);

#define SHAKE() \
    g_current_controller->args[6] = 3; \
    g_current_controller->args[7] = 1; \
    controller_clone_alloc(0x15, camera_shake_single_tick)
#define ROOM scene_floors[id]
#define X (player_actor->x >> 8)
#define ABS(d) ((d) < 0 ? -(d) : (d))
#define WAIT_FOR_ACTION() \
    while (D_802F5E30) \
        controller_wait(1)

void earth_cycle_floor_transition_frames(void)
{
    /* Earth texture group 1 passes exactly six frames. */
    struct Img *frames[6];
    int id, i, left, right;

    index_texture_frames(frames);
    queue_texture_frame((byte *)frames[0]);
    for (;;) {
        while (!*(short *)field_802F5E20 || !(id = earth_find_near_collapsing_floor()) ||
               controller_find_masked(2, 0xFFFF))
            controller_wait(1);
        SHAKE();
        sfx_play_panned(0xA5, 0, sfx_pan_at_world_x(ROOM.x));
        controller_wait(60);
        if ((i = earth_find_near_collapsing_floor()) != 0)
            id = i;
        sfx_play_panned(0xA6, 0, sfx_pan_at_world_x(ROOM.x));
        for (i = 1; i < 5; i++) {
            queue_texture_frame((byte *)frames[i]);
            controller_wait(10);
        }
        queue_texture_frame((byte *)frames[5]);
        if (g_player_controller->action == 0x502)
            controller_exit_current();
        for (i = 0; D_802F597C[i]; i++)
            field_801AE580[D_802F597C[i]] = 0;
        field_802F5E2C = 0;
        for (i = 0; i < 240 || field_802F5E2C; i++) {
            if (g_player_controller->action == 0x502)
                controller_exit_current();
            if (controller_find_masked(2, 0xFFFF))
                break;
            id = earth_find_near_collapsing_floor();
            if (id) {
                left = ROOM.x + ROOM.left;
                right = ROOM.x + ROOM.right;
                if (ROOM.y < (player_actor->y >> 8) &&
                    ((ROOM.y < (player_actor->previous_y >> 8) && X > left - 10 && X < right + 10) ||
                     (X > left && X < right))) {
                    if ((actor_left_fixed(player_actor) >> 8) < left) {
                        if ((int)player_actor->velocity_x <= 0x2ECC0)
                            player_actor->velocity_x = 0x2ECC0;
                    } else if ((actor_right_fixed(player_actor) >> 8) > right) {
                        if ((int)player_actor->velocity_x >= -0x2ECC0)
                            player_actor->velocity_x = -0x2ECC0;
                    } else {
                        player_actor->velocity_x = 0;
                    }
                    trigger_window.y_mode = 1;
                    field_8009FBE8 = 1;
                    trigger_window.y = trigger_window.min_y = trigger_window.max_y = ROOM.y * 256 - field_8009A8E4;
                    D_802F5E30 = (left + right) * 128;
                    D_802F5E34 = ROOM.y * 256;
                    actor_set_input_map(player_actor, (int)field_8009F988);
                    field_800BF308 = 1;
                    if ((id == 30) | (id == 51)) {
                        install_action(g_player_controller, earth_reposition_from_floor_pair);
                        WAIT_FOR_ACTION();
                        i = 240;
                    } else if (id == 45 || id == 46) {
                        install_action(g_player_controller, earth_reposition_and_restart_platforms);
                        WAIT_FOR_ACTION();
                        controller_wait(30);
                        i = 240;
                    } else if (id == 24) {
                        install_action(g_player_controller, earth_reposition_from_floor_24);
                        WAIT_FOR_ACTION();
                        controller_wait(30);
                        i = 240;
                    } else {
                        install_action(g_player_controller, earth_player_floor_drop);
                        controller_exit_current();
                    }
                }
            }
            controller_wait(1);
        }
        if (ABS(X - scene_floors[30].x) < 210) {
            SHAKE();
            sfx_play_panned(0xA6, 0, sfx_pan_at_world_x(scene_floors[30].x));
        } else if ((id = earth_find_near_collapsing_floor()) != 0) {
            SHAKE();
            sfx_play_panned(0xA6, 0, sfx_pan_at_world_x(ROOM.x));
        }
        for (i = 0; D_802F597C[i]; i++)
            field_801AE580[D_802F597C[i]] = 1;
        for (i = 5; i >= 0; i--) {
            queue_texture_frame((byte *)frames[i]);
            controller_wait(10);
        }
        controller_wait(180);
    }
}
