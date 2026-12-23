#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"
#include "earth_regions.h"
#include "scene_block.h"

extern int actor_top_fixed(Actor *);
extern void controller_remove_masked(u16, u16);
extern byte input_map_empty[], scene_block_active[];
extern short field_802F5C2C[], field_802F5C58[];
extern void continue_panel_run(void), rope_run_motion(void), camera_shake_single_tick(void);
extern int scene_advance_frame(int);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_world_x(int);
extern void wess_stop_tag(int);
extern void earth_cycle_wall_spikes(void), earth_run_later_lift_sequence(void), earth_player_pose_on_pillar(void), earth_open_first_award_gate(void);
extern u16 g_stage_selector;
extern Trigger *scene_trigger;
extern u32 stage_awards;
/* Same pointer word as player_actor. The original reloads it inside the
 * negative-index path before clearing +E8. Keep the two reads distinct. */
extern Actor *earth_player_reload;
extern StageSound field_80111EB8;

typedef struct {
    byte pad0[0x42];
    u16 field42;
    byte pad44[0x74];
} ViewB8;
extern ViewB8 *moving_records, moving_record_starts[];

#define PLATFORM scene_objects[0x54]
#define PLAYER_TOP ((actor_top_fixed(player_actor) >> 8) - player_actor->body_height * 2)
#define OVERLAP (actor_left_fixed(player_actor) < (PLATFORM.x + 0xAE) * 256 && \
                 actor_right_fixed(player_actor) > (PLATFORM.x - 0xAE) * 256)
#define MOVE_PAIR(amount) \
    PLATFORM.y += amount; \
    scene_objects[0xDA].y += amount; \
    scene_blocks[20].y += amount; \
    scene_blocks[34].y += amount
#define NEXT_PHASE() \
    controller_remove_masked(0x180, 0xFFFF); \
    moving_records->field42 -= 0x1356; \
    g_current_controller->args[6] = 0; \
    g_current_controller->args[7] = (u32)moving_record_starts; \
    controller_clone_alloc(0x180, rope_run_motion); \
    controller_clone_alloc(0x15, earth_run_later_lift_sequence); \
    controller_exit_current()

void earth_run_first_lift(void)
{
    int i, top, floor, gap, delta;
    scene_objects[0x390].frame = 0;
    scene_advance_frame(0x390);
    if ((short)g_stage_selector >= 3) {
        scene_trigger[1].active = 1;
        scene_blocks[14].x = 0x370;
        PLATFORM.flags = scene_objects[0x391].flags + 1;
        scene_trigger[16].active = 1;
        MOVE_PAIR(0x14FF);
        scene_objects[0xBC].y = 0x73;
        scene_objects[0xDB].y = 0x73;
        controller_wait(4);
        NEXT_PHASE();
    }
    scene_block_active[0x22] = 0;
    while (!g_player_controller->rope_attached || PLAYER_TOP < 0) {
        if (!g_player_controller->rope_attached && OVERLAP) {
            top = PLAYER_TOP;
            if (top < PLATFORM.y + 0x67 && g_player_controller->airborne_ticks) {
                int adjustment = top - 0x67;
                player_actor->previous_y = player_actor->y;
                player_actor->y += PLATFORM.y - adjustment;
                if ((int)player_actor->velocity_y < 0)
                    player_actor->velocity_y = 0;
            }
        }
        controller_wait(1);
    }

    g_current_controller->args[6] = (u32)field_802F5C2C;
    g_current_controller->args[7] = 0;
    controller_clone_alloc(0x53, earth_cycle_wall_spikes);
    g_current_controller->args[6] = (u32)field_802F5C58;
    g_current_controller->args[7] = 60;
    controller_clone_alloc(0x53, earth_cycle_wall_spikes);
    controller_clone_alloc(0x15, earth_open_first_award_gate);
    field_80111EB8.trigger.flags = 0;
    sfx_play_tagged(0xA7, 10, sfx_pan_at_world_x(PLATFORM.x), &field_80111EB8.trigger);
    for (i = 0; i < 0x433 && !(stage_awards & 1); i++) {
        MOVE_PAIR(5);
        field_80111EB8.trigger.pan = sfx_pan_at_world_x(PLATFORM.x);
        wess_queue_tag_update(10, &field_80111EB8);
        if (!g_player_controller->rope_attached && OVERLAP) {
            top = PLAYER_TOP;
            if (top < PLATFORM.y + 0x67 &&
                (g_player_controller->airborne_ticks || (int)player_actor->held_floor < 0)) {
                if ((int)player_actor->held_floor < 0) {
                    SceneFloor *p = &scene_floors[~(int)player_actor->held_floor];
                    p->flags &= ~0x800;
                    earth_player_reload->held_floor = 0;
                }
                delta = top - 0x67;
                player_actor->previous_y = player_actor->y;
                player_actor->y += PLATFORM.y - delta;
                if ((int)player_actor->velocity_y < 0)
                    player_actor->velocity_y = 0;
                floor = scene_floors[13].y * 256;
                if (player_actor->y > floor) {
                    g_player_controller->floor_y = floor;
                    player_actor->y = floor;
                    g_player_controller->airborne_ticks = 0;
                    actor_clear_motion(player_actor);
                }
                top = PLAYER_TOP;
            }
            if (i == 0x3F0)
                scene_block_active[0x14] = 0;
            if (player_actor->y == scene_floors[13].y * 256 && top < PLATFORM.y + 0x67) {
                int y = scene_floors[13].y - 0x67;
                gap = (y - PLATFORM.y) >> 1;
                if (gap < 0x43)
                    g_player_controller->args[6] = 2;
                else if (gap < 0x52)
                    g_player_controller->args[6] = 3;
                else
                    g_player_controller->args[6] = 1;
                install_action(g_player_controller, earth_player_pose_on_pillar);
                if (i == 0x414)
                    sfx_play_panned(0xB8, 0, 0x3F);
                if (i == 0x421)
                    sfx_play_panned(0xB8, 0, 0x3F);
                if (i == 0x42E)
                    sfx_play_panned(0xB7, 0, 0x3F);
                if (i == 0x432) {
                    sfx_play_panned(0x1A, 0, 0x3F);
                    g_player_controller->health = 0;
                    g_player_controller->action = 0x502;
                    player_actor->flags |= 0x20;
                    actor_set_input_map(player_actor, (int)input_map_empty);
                    special_lock = 1;
                }
            }
        }
        controller_wait(1);
    }
    wess_stop_tag(10);
    if (!(stage_awards & 1)) {
        sfx_play_panned(0xA8, 0, sfx_pan_at_world_x(PLATFORM.x));
        g_current_controller->args[6] = 1;
        g_current_controller->args[7] = 2;
        controller_clone_alloc(0x15, camera_shake_single_tick);
    }
    scene_objects[0xBC].y = 0x73;
    scene_objects[0xDB].y = 0x73;
    if (g_player_controller->action == 0x502)
        continue_panel_run();
    NEXT_PHASE();
}
