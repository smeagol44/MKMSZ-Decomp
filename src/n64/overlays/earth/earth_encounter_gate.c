#include "action_calls.h"
#include "scene_trigger.h"

typedef struct {
    byte pad[0xC];
    int origin_x, origin_y, origin_z;
    int frame[8];
    short flags, count;
    int *frames;
    int color_source, index;
} Region;

typedef struct {
    int x, y;
    byte pad8[0x34];
} Record3C;

extern Region *scene_objects;
extern Record3C *scene_blocks;
extern int gameplay_hold;
extern byte music_track_params[];
extern short field_802F5E38;
extern void camera_shake_single_tick(void);
extern int scene_advance_from_source(int, int), scene_reverse_from_source(int, int);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_world_x(int);
extern void earth_boss_start(void);
extern void wess_play_tagged_event_with_params(int, int, int);
extern void wess_stop_tag(int);
extern void earth_boss_lift_cycle(void);
extern short g_stage_selector;
extern void pickup_action(void);
extern Trigger *scene_trigger;

#define RESET() \
    scene_objects[0x40A].index = 0; \
    scene_objects[0x40A].origin_x = scene_objects[0x40A].frame[5]; \
    scene_objects[0x40A].origin_y = scene_objects[0x40A].frame[6]; \
    scene_objects[0x40A].origin_z = scene_objects[0x40A].frame[7]

void earth_run_encounter_gate(void)
{
    int saved0, saved4;
    int i, frame;
    register int previous __asm__("$17");

    if (g_stage_selector != 4) {
        /* A count <= 2 skips every write to s1 before the reverse loop. */
        __asm__("" : "=r"(previous));
        frame = previous;
        RESET();
        scene_advance_from_source(0x40A, 0x390);
        do {
            controller_wait(4);
        } while (field_802F5E38);
        controller_wait(120);
        saved0 = scene_blocks[32].x;
        saved4 = scene_blocks[32].y;
        i = 1;
        sfx_play_panned(0xCA, 0, sfx_pan_at_world_x(scene_objects[0x40A].frame[5]));
        for (; i < scene_objects[0x390].count - 1; i++) {
            frame = scene_advance_from_source(0x40A, 0x390);
            if (frame < 18)
                scene_blocks[32].x += 5;
            if (frame == 18) {
                scene_blocks[32].x -= 90;
                scene_blocks[32].y -= 287;
            }
            controller_wait(4);
        }
        while (player_actor->x <= 0x1B2777 ||
               (((g_player_controller->action != 0x303) & (g_player_controller->action != 0x305)) &&
                ((g_player_controller->action != 0x307) & (g_player_controller->action != 0x30E))))
            controller_wait(2);
        gameplay_hold = 1;
        g_player_controller->request = 0;
        install_action(g_player_controller, pickup_action);
        sfx_play_panned(0xCA, 0, sfx_pan_at_world_x(scene_objects[0x40A].frame[5]));
        while (frame >= 2) {
            frame = scene_reverse_from_source(0x40A, 0x390);
            controller_wait(2);
        }
        g_current_controller->args[6] = 1;
        g_current_controller->args[7] = 1;
        controller_clone_alloc(0x15, camera_shake_single_tick);
        special_lock = 0;
        gameplay_hold = 0;
        scene_blocks[32].x = saved0;
        scene_blocks[32].y = saved4;
    } else {
        RESET();
    }
    wess_stop_tag(1);
    wess_play_tagged_event_with_params(0x21F, 1, (int)music_track_params);
    controller_clone_alloc(0x15, earth_boss_start);
    controller_clone_alloc(0x15, earth_boss_lift_cycle);
    scene_trigger[12].active = 1;
    controller_exit_current();
}
