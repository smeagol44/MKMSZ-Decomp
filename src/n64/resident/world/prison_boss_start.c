#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"
#include "resource_calls.h"

typedef struct { byte pad[0x88]; short sx, sy; } ActorScale;

extern int __osEepromTimer;
extern u32 arena_bump_alloc(u32 size);
extern void arena_rewind(u32 payload);
extern void controller_remove_masked(u16, u16);
extern int prison_bridge_boss_active;
extern int field_8009F714;
extern int boss_min_x;
extern short field_800C11BE;
extern Controller *prison_bridge_boss;
extern short loading_text_active;
extern byte *field_80111EFC;
extern Controller *boss_controller;
extern int game_clock;
extern byte *prison_dropped_weapon_file;
extern Actor *encounter_actor;
extern int boss_max_x;
extern short field_802C1AB0;
extern byte *prison_bridge_boss_file;
extern byte *field_802E6E50;
extern short field_802E8298;
extern void stage_set_texture_package(int *p);
extern void draw_load_wait_text(void);
extern int actor_faces_player(void);
extern void launch_texture_groups(int);
extern void remove_active_opponents(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_play_poses_backward(void);
extern void scene_play_poses_forward(void);
extern void scene_select_pose_stream(byte *base, int index);
extern void prison_bridge_boss_mirror(void);
extern void prison_bridge_boss_run(void);
extern void prison_bridge_boss_push_player_out(void);
extern short g_stage_selector;
extern void prison_802F1D34(void);
extern int raw_file_load(int id, void *dst);
extern u16 health_by_kind[];
extern int field_800EEB84;
extern short field_80111EF8;

static __inline__ int swap_word(u32 u)
{
    return (u >> 24) | (((int)u >> 8) & 0xFF00) | ((u << 8) & 0xFF0000) | (u << 24);
}

void prison_boss_start(void)
{
    short i;
    int frame;
    register int previous __asm__("$17");

    prison_802F1D34();
    /* 8006FCB4 reads s1 before 8006FCDC sets the current frame. */
    __asm__("" : "=r"(previous));
    frame = previous;
    prison_bridge_boss_active = 1;
    field_802C1AB0 = 0;
    boss_min_x = 0x8AD200;
    boss_max_x = 0x921600;
    field_8009F714 = 4;
    prison_bridge_boss = g_current_controller;
    __osEepromTimer = game_clock;
    field_800EEB84 = game_clock;
    if (g_stage_selector != 9) {
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        controller_remove_masked(0x70, 0xFFFF);
        remove_active_opponents();
        arena_rewind((u32)prison_dropped_weapon_file);
        prison_bridge_boss_file = (byte *)arena_bump_alloc(file_unpacked_size(0x54));
        raw_file_load(0x54, prison_bridge_boss_file);
        field_802E6E50 = (byte *)arena_bump_alloc(file_unpacked_size(0x55));
        raw_file_load(0x55, field_802E6E50);
        field_80111EFC = (byte *)arena_bump_alloc(file_unpacked_size(0x58));
        raw_file_load(0x58, field_80111EFC);
        loading_text_active = 0;
    }
    stage_set_texture_package((int *)field_80111EFC);
    launch_texture_groups(2);
    g_current_controller->actor = encounter_actor;
    encounter_actor->kind = 0x1F;
    prison_bridge_boss->health = health_by_kind[encounter_actor->kind];
    field_80111EF8 = 0;
    boss_controller = prison_bridge_boss;
    ((ActorScale *)encounter_actor)->sy = 0x70;
    ((ActorScale *)encounter_actor)->sx = 0x70;
    encounter_actor->render |= 0x10;
    player_actor->draw_priority = 0x3C;
    prison_bridge_boss->arg0 = -0x805;
    prison_bridge_boss->args[1] = -6U;
    prison_bridge_boss->args[0] = 0;
    encounter_actor->x = 0x8E8000;
    encounter_actor->y = -0x2D00;
    encounter_actor->z = 0x37226;
    if (g_stage_selector != 9) {
        encounter_actor->yaw = 0x400;
        prison_bridge_boss_pose->frame = 0;
        scene_select_pose_stream(prison_bridge_boss_file, 4);
        encounter_pose_step_forward();
        scene_play_poses_forward();
        prison_bridge_boss_pose->frame = 0;
        scene_select_pose_stream(prison_bridge_boss_file, 0);
        sfx_play_panned(0xAC, 6, sfx_pan_at_fixed_x(encounter_actor->x));
        for (i = 0; i < 15; i++) {
            encounter_pose_step_forward();
            controller_wait(4);
        }
        prison_bridge_boss_pose->frame = 0;
        scene_select_pose_stream(prison_bridge_boss_file, 2);
        while ((encounter_actor->z > 1) | (frame != 37)) {
            frame = encounter_pose_step_forward();
            if ((frame == 17) | (frame == 33)) {
                sfx_play_panned(0x208, 0, sfx_pan_at_fixed_x(encounter_actor->x));
                sfx_play_panned(0x22D, 0, sfx_pan_at_fixed_x(encounter_actor->x));
            }
            if (frame == 37)
                prison_bridge_boss_pose->frame = 5;
            if ((u32)(frame - 6) < 11 || (u32)(frame - 22) < 11)
                encounter_actor->z += prison_bridge_boss->arg0;
            if (encounter_actor->z <= 0)
                encounter_actor->z = 1;
            controller_wait(2);
        }
        encounter_actor->z = 1;
        controller_clone_alloc(0x15, prison_bridge_boss_push_player_out);
        scene_select_pose_stream(prison_bridge_boss_file, 2);
        prison_bridge_boss_pose->frame = 6;
        scene_play_poses_backward();
        scene_select_pose_stream(prison_bridge_boss_file, 1);
        if ((actor_faces_player() & 0xFFFF) == 0x4000) {
            prison_bridge_boss_pose->frame = 0;
            scene_play_poses_forward();
            encounter_actor->yaw = 0;
            prison_bridge_boss_mirror();
        } else {
            encounter_actor->yaw = 0;
            prison_bridge_boss_pose->frame = swap_word(((u32 *)g_current_controller->stream)[1]);
            scene_play_poses_backward();
        }
    } else {
        controller_clone_alloc(0x15, prison_bridge_boss_push_player_out);
        encounter_actor->yaw = 0;
    }
    prison_bridge_boss_pose->frame = 0;
    g_current_controller->action = 0x303;
    scene_select_pose_stream(prison_bridge_boss_file, 0);
    encounter_actor->z = 0;
    field_800C11BE = 0;
    field_802E8298 = 0;
    g_stage_selector = 9;
    RESUME_WITH_TARGET(prison_bridge_boss_run);
}
