/* Earth boss: light and heavy hit reactions. */
#include "action_calls.h"
#include "restart.h"
#include "actors.h"

extern Controller *earth_boss;
extern short field_802C184C;
extern int earth_boss_file;
extern Actor *encounter_actor;
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int);
extern void scene_play_poses_forward(void);
extern void earth_boss_apply_damage(int);
typedef struct {
    byte pad[0x44];
    int frame_index;
} Record44;
extern Record44 *earth_boss_pose;
extern void earth_boss_run(void);
extern int actor_faces_player(void);
extern void earth_boss_mirror(void);
extern void earth_boss_guard_above(void);
typedef struct {
    byte pad[0x44];
    int frame_index;
} BridgeView;
extern void scene_play_poses_backward(void);

void earth_boss_stand(void)
{
    Controller *c;
    if (g_current_controller->action == 0x305 && (u16)actor_faces_player() == 0x8000) {
        int x, v;
        scene_select_pose_stream(earth_boss_file, 1);
        x = ((int *)g_current_controller->stream)[1];
        v = ((u32)x >> 24) | ((x >> 8) & 0xFF00) | ((x << 8) & 0xFF0000) | (x << 24);
        earth_boss_pose->frame_index = v;
        scene_play_poses_backward();
    }
    c = g_current_controller;
    if (c->action != 0x303) {
        earth_boss_pose->frame_index = 0;
        c->action = 0x303;
        scene_select_pose_stream(earth_boss_file, 0);
    }
}

void earth_boss_light_hit(void)
{
    int sfx, sfx2;
    field_802C184C = 0;
    earth_boss_apply_damage(2);
    earth_boss->action = 0x503;
    if (random_permille(500) == 0x8000) sfx = 3; else sfx = 4;
    sfx2 = 0xB0;
    gameplay_sfx_wrapper(sfx, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    if (random_permille(500) == 0x8000) sfx2 = 0xAF;
    gameplay_sfx_wrapper(sfx2, 6, sfx_pan_at_fixed_x(encounter_actor->x));
    scene_select_pose_stream(earth_boss_file, 15);
    earth_boss_pose->frame_index = 0;
    scene_play_poses_forward();
    RESUME_WITH_TARGET(earth_boss_run);
}

void earth_boss_heavy_hit_still(void)
{
    short n = field_802C184C;
    int sfx;
    if (n) {
        if (random_permille(500) == 0x8000) sfx = 3; else sfx = 4;
        gameplay_sfx_wrapper(sfx, 0, sfx_pan_at_fixed_x(encounter_actor->x));
        earth_boss_guard_above();
    } else {
        field_802C184C = n + 1;
        if ((u16)actor_faces_player() == 0x4000) earth_boss_mirror();
        earth_boss_apply_damage(5);
        earth_boss->action = 0x503;
        gameplay_sfx_wrapper(0x14, 0, sfx_pan_at_fixed_x(encounter_actor->x));
        gameplay_sfx_wrapper(0xAE, 6, sfx_pan_at_fixed_x(encounter_actor->x));
        scene_select_pose_stream(earth_boss_file, 0x10);
        earth_boss_pose->frame_index = 0;
        scene_play_poses_forward();
    }
    RESUME_WITH_TARGET(earth_boss_run);
}
