#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"
#include "resource_calls.h"

typedef struct { byte pad[0x88]; short sx, sy; } ActorScale;

extern int D_800BF280;
extern u32 arena_bump_alloc(u32 size);
extern void arena_rewind(u32 payload);
extern void controller_remove_masked(u16, u16);
extern int field_8009A8DC;
extern int field_8009F714;
extern int field_800BF358;
extern short field_800C11BE;
extern Controller *field_800C11DC;
extern short field_800C255A;
extern byte *field_80111EFC;
extern Controller *field_801AE548;
extern int field_802C0CE8;
extern byte *field_802C0FA0;
extern Actor *field_802C1900;
extern int field_802C1928;
extern short field_802C1AB0;
extern byte *field_802C1AB8;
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
extern void earth_boss_turn(void);
extern void prison_bridge_boss_push_player_out(void);
extern short g_stage_selector;
extern void prison_802F1D34(void);
extern int raw_file_load(int id, void *dst);
extern u16 field_800A5F54[];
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
    field_8009A8DC = 1;
    field_802C1AB0 = 0;
    field_800BF358 = 0x8AD200;
    field_802C1928 = 0x921600;
    field_8009F714 = 4;
    field_800C11DC = g_current_controller;
    D_800BF280 = field_802C0CE8;
    field_800EEB84 = field_802C0CE8;
    if (g_stage_selector != 9) {
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        controller_remove_masked(0x70, 0xFFFF);
        remove_active_opponents();
        arena_rewind((u32)field_802C0FA0);
        field_802C1AB8 = (byte *)arena_bump_alloc(file_unpacked_size(0x54));
        raw_file_load(0x54, field_802C1AB8);
        field_802E6E50 = (byte *)arena_bump_alloc(file_unpacked_size(0x55));
        raw_file_load(0x55, field_802E6E50);
        field_80111EFC = (byte *)arena_bump_alloc(file_unpacked_size(0x58));
        raw_file_load(0x58, field_80111EFC);
        field_800C255A = 0;
    }
    stage_set_texture_package((int *)field_80111EFC);
    launch_texture_groups(2);
    g_current_controller->actor = field_802C1900;
    field_802C1900->kind = 0x1F;
    field_800C11DC->health = field_800A5F54[field_802C1900->kind];
    field_80111EF8 = 0;
    field_801AE548 = field_800C11DC;
    ((ActorScale *)field_802C1900)->sy = 0x70;
    ((ActorScale *)field_802C1900)->sx = 0x70;
    field_802C1900->render |= 0x10;
    player_actor->draw_priority = 0x3C;
    field_800C11DC->arg0 = -0x805;
    field_800C11DC->args[1] = -6U;
    field_800C11DC->args[0] = 0;
    field_802C1900->x = 0x8E8000;
    field_802C1900->y = -0x2D00;
    field_802C1900->z = 0x37226;
    if (g_stage_selector != 9) {
        field_802C1900->yaw = 0x400;
        field_802ECD70->frame = 0;
        scene_select_pose_stream(field_802C1AB8, 4);
        encounter_pose_step_forward();
        scene_play_poses_forward();
        field_802ECD70->frame = 0;
        scene_select_pose_stream(field_802C1AB8, 0);
        sfx_play_panned(0xAC, 6, sfx_pan_at_fixed_x(field_802C1900->x));
        for (i = 0; i < 15; i++) {
            encounter_pose_step_forward();
            controller_wait(4);
        }
        field_802ECD70->frame = 0;
        scene_select_pose_stream(field_802C1AB8, 2);
        while ((field_802C1900->z > 1) | (frame != 37)) {
            frame = encounter_pose_step_forward();
            if ((frame == 17) | (frame == 33)) {
                sfx_play_panned(0x208, 0, sfx_pan_at_fixed_x(field_802C1900->x));
                sfx_play_panned(0x22D, 0, sfx_pan_at_fixed_x(field_802C1900->x));
            }
            if (frame == 37)
                field_802ECD70->frame = 5;
            if ((u32)(frame - 6) < 11 || (u32)(frame - 22) < 11)
                field_802C1900->z += field_800C11DC->arg0;
            if (field_802C1900->z <= 0)
                field_802C1900->z = 1;
            controller_wait(2);
        }
        field_802C1900->z = 1;
        controller_clone_alloc(0x15, prison_bridge_boss_push_player_out);
        scene_select_pose_stream(field_802C1AB8, 2);
        field_802ECD70->frame = 6;
        scene_play_poses_backward();
        scene_select_pose_stream(field_802C1AB8, 1);
        if ((actor_faces_player() & 0xFFFF) == 0x4000) {
            field_802ECD70->frame = 0;
            scene_play_poses_forward();
            field_802C1900->yaw = 0;
            prison_bridge_boss_mirror();
        } else {
            field_802C1900->yaw = 0;
            field_802ECD70->frame = swap_word(((u32 *)g_current_controller->stream)[1]);
            scene_play_poses_backward();
        }
    } else {
        controller_clone_alloc(0x15, prison_bridge_boss_push_player_out);
        field_802C1900->yaw = 0;
    }
    field_802ECD70->frame = 0;
    g_current_controller->action = 0x303;
    scene_select_pose_stream(field_802C1AB8, 0);
    field_802C1900->z = 0;
    field_800C11BE = 0;
    field_802E8298 = 0;
    g_stage_selector = 9;
    RESUME_WITH_TARGET(earth_boss_turn);
}
