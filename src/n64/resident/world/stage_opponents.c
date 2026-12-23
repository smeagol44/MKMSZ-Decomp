#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"
#include "resource_calls.h"

typedef struct { u16 high, low; } Scale;

extern u16 field_800A5F54[];
extern int D_800BF280;
extern u32 arena_bump_alloc(u32 size);
extern void arena_rewind(u32 payload);
extern void controller_remove_masked(u16, u16);
extern int field_8009A8DC;
extern int field_8009F714;
extern signed char field_800A0320;
extern int field_800BF358;
extern short field_800C11BE;
extern Controller *field_800C11DC;
extern short field_800C255A;
extern void *field_80111528;
extern Controller *field_801AE548;
extern int field_802C0CE8;
extern Actor *field_802C1900;
extern int field_802C1928;
extern short field_802C1AB0;
extern int field_802C1AB8;
extern byte *field_802E6E50;
extern short field_802E8298;
extern void draw_load_wait_text(void);
extern void remove_active_opponents(void);
extern void earth_boss_turn(void);
extern void prison_bridge_boss_push_player_out(void);
extern int raw_file_load(int id, void *dst);
extern int field_800EEB84;
extern short field_80111EF8;

void bridge_boss_start_of_kind(void)
{
    u32 file;

    field_800A0320 = 1;
    field_800C11DC = g_current_controller;
    field_802C1900->kind = (u16)g_current_controller->arg0;
    g_current_controller->action = 0;
    controller_wait(2);
    field_802C1900->flags &= ~0x20;
    field_802C1AB0 = 0;
    D_800BF280 = field_802C0CE8;
    field_800EEB84 = field_802C0CE8;
    field_8009A8DC = 1;
    field_8009F714 = 4;
    field_802ECD70[31].y += 0x4E20U;
    field_800BF358 = field_802C1900->x - 0x10000U;
    field_802C1928 = field_802C1900->x + 0x10000U;
    if (controller_find_masked(0x18U, 0xFFFFU) == 0) {
        controller_clone_alloc(0x18, prison_bridge_boss_push_player_out);
    }
    controller_remove_masked(0x70U, 0xFFFFU);
    remove_active_opponents();
    if (field_80111528) {
        arena_rewind((u32)field_80111528);
        field_80111528 = 0;
    } else {
        controller_remove_masked(0x50U, 0xFFFFU);
    }
    controller_clone_alloc(0x15, draw_load_wait_text);
    controller_wait(4);
    file = arena_bump_alloc(file_unpacked_size(0x54));
    field_802C1AB8 = file;
    raw_file_load(0x54, (void *)file);
    file = arena_bump_alloc(file_unpacked_size(0x55));
    field_802E6E50 = (byte *)file;
    raw_file_load(0x55, (void *)file);
    g_current_controller->actor = field_802C1900;
    field_800C11DC->health = field_800A5F54[field_802C1900->kind];
    ((Scale *)&field_802C1900->scale)->high = ((Scale *)&field_802C1900->scale)->low = 0x70;
    field_802C1900->z = 0;
    field_802C1900->render |= 0x10;
    player_actor->draw_priority = 0x3C;
    field_800C11DC->arg0 = -0x805;
    field_800C11DC->args[0] = 0;
    field_800C11DC->args[1] = -6U;
    /* Keep the second Z clear after writing controller arguments. */
    field_802C1900->yaw = 0;
    field_802C1900->z = 0;
    field_800C255A = 0;
    field_80111EF8 = 0;
    field_800C11BE = 0;
    field_802E8298 = 0;
    field_801AE548 = field_800C11DC;
    RESUME_WITH_TARGET(earth_boss_turn);
}

extern void scene_select_pose_stream(byte *, int);
extern int field_802C0FF0;

static __inline__ int frame_count(u32 *stream)
{
    u32 v = stream[1];
    return (v >> 24) | (((int)v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | ((v << 24) & 0xFF000000);
}

void prison_show_capturing_boss(void)
{
    /* Prison 802F0EC4 passes its current controller in the argument word. */
    Controller *parent = (Controller *)g_current_controller->arg0;
    u32 *stream;
    short i;
    int frame;

    field_802C1900->yaw = 0;
    field_802C1900->flags &= ~0x20;
    g_current_controller->actor = field_802C1900;
    field_800C255A = 0;
    field_80111EF8 = 0;
    field_800C11DC = g_current_controller;
    field_8009F714 = 4;
    field_802C1900->y = 0xC000;
    field_802C1900->z = 0x3200;
    ((Scale *)&field_802C1900->scale)->high = ((Scale *)&field_802C1900->scale)->low = 0x70;
    field_802C1900->x = 0x430100;
    field_802C1900->render |= 0x10;
    g_current_controller->arg0 = -0x805;
    g_current_controller->health = 0x64;
    g_current_controller->args[1] = -6U;
    g_current_controller->args[0] = 0;
    field_802C1900->yaw = 0x400;
    for (i = 0; i < 15; ++i)
        field_802ECD70[i].flags = field_802C0FF0 + 1U;
    field_802ECD70->frame = 0;
    scene_select_pose_stream((byte *)field_802C1AB8, 1);
    stream = (u32 *)g_current_controller->stream;
    encounter_pose_step_forward();
    while (player_actor->x < 0x419CE0)
        controller_wait(2);

    i = 0;
    do {
        ++i;
        frame = encounter_pose_step_forward();
        if (i == 12)
            parent->arg0 = 0;
        controller_wait(2);
    } while (frame < frame_count(stream) - 1);
    field_802ECD70->frame = 0;
    g_current_controller->action = 0x303;
    scene_select_pose_stream((byte *)field_802C1AB8, 0);
    for (;;) {
        encounter_pose_step_forward();
        controller_wait(4);
    }
}
