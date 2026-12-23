#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"
#include "resource_calls.h"

typedef struct { u16 high, low; } Scale;

extern u16 health_by_kind[];
extern int __osEepromTimer;
extern u32 arena_bump_alloc(u32 size);
extern void arena_rewind(u32 payload);
extern void controller_remove_masked(u16, u16);
extern int prison_bridge_boss_active;
extern int field_8009F714;
extern signed char field_800A0320;
extern int boss_min_x;
extern short field_800C11BE;
extern Controller *prison_bridge_boss;
extern short loading_text_active;
extern void *grunt_shot_file;
extern Controller *boss_controller;
extern int game_clock;
extern Actor *encounter_actor;
extern int boss_max_x;
extern short field_802C1AB0;
extern int prison_bridge_boss_file;
extern byte *field_802E6E50;
extern short field_802E8298;
extern void draw_load_wait_text(void);
extern void remove_active_opponents(void);
extern void prison_bridge_boss_run(void);
extern void prison_bridge_boss_push_player_out(void);
extern int raw_file_load(int id, void *dst);
extern int field_800EEB84;
extern short field_80111EF8;

void bridge_boss_start_of_kind(void)
{
    u32 file;

    field_800A0320 = 1;
    prison_bridge_boss = g_current_controller;
    encounter_actor->kind = (u16)g_current_controller->arg0;
    g_current_controller->action = 0;
    controller_wait(2);
    encounter_actor->flags &= ~0x20;
    field_802C1AB0 = 0;
    __osEepromTimer = game_clock;
    field_800EEB84 = game_clock;
    prison_bridge_boss_active = 1;
    field_8009F714 = 4;
    prison_bridge_boss_pose[31].y += 0x4E20U;
    boss_min_x = encounter_actor->x - 0x10000U;
    boss_max_x = encounter_actor->x + 0x10000U;
    if (controller_find_masked(0x18U, 0xFFFFU) == 0) {
        controller_clone_alloc(0x18, prison_bridge_boss_push_player_out);
    }
    controller_remove_masked(0x70U, 0xFFFFU);
    remove_active_opponents();
    if (grunt_shot_file) {
        arena_rewind((u32)grunt_shot_file);
        grunt_shot_file = 0;
    } else {
        controller_remove_masked(0x50U, 0xFFFFU);
    }
    controller_clone_alloc(0x15, draw_load_wait_text);
    controller_wait(4);
    file = arena_bump_alloc(file_unpacked_size(0x54));
    prison_bridge_boss_file = file;
    raw_file_load(0x54, (void *)file);
    file = arena_bump_alloc(file_unpacked_size(0x55));
    field_802E6E50 = (byte *)file;
    raw_file_load(0x55, (void *)file);
    g_current_controller->actor = encounter_actor;
    prison_bridge_boss->health = health_by_kind[encounter_actor->kind];
    ((Scale *)&encounter_actor->scale)->high = ((Scale *)&encounter_actor->scale)->low = 0x70;
    encounter_actor->z = 0;
    encounter_actor->render |= 0x10;
    player_actor->draw_priority = 0x3C;
    prison_bridge_boss->arg0 = -0x805;
    prison_bridge_boss->args[0] = 0;
    prison_bridge_boss->args[1] = -6U;
    /* Keep the second Z clear after writing controller arguments. */
    encounter_actor->yaw = 0;
    encounter_actor->z = 0;
    loading_text_active = 0;
    field_80111EF8 = 0;
    field_800C11BE = 0;
    field_802E8298 = 0;
    boss_controller = prison_bridge_boss;
    RESUME_WITH_TARGET(prison_bridge_boss_run);
}

extern void scene_select_pose_stream(byte *, int);
extern int front_layer;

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

    encounter_actor->yaw = 0;
    encounter_actor->flags &= ~0x20;
    g_current_controller->actor = encounter_actor;
    loading_text_active = 0;
    field_80111EF8 = 0;
    prison_bridge_boss = g_current_controller;
    field_8009F714 = 4;
    encounter_actor->y = 0xC000;
    encounter_actor->z = 0x3200;
    ((Scale *)&encounter_actor->scale)->high = ((Scale *)&encounter_actor->scale)->low = 0x70;
    encounter_actor->x = 0x430100;
    encounter_actor->render |= 0x10;
    g_current_controller->arg0 = -0x805;
    g_current_controller->health = 0x64;
    g_current_controller->args[1] = -6U;
    g_current_controller->args[0] = 0;
    encounter_actor->yaw = 0x400;
    for (i = 0; i < 15; ++i)
        prison_bridge_boss_pose[i].flags = front_layer + 1U;
    prison_bridge_boss_pose->frame = 0;
    scene_select_pose_stream((byte *)prison_bridge_boss_file, 1);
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
    prison_bridge_boss_pose->frame = 0;
    g_current_controller->action = 0x303;
    scene_select_pose_stream((byte *)prison_bridge_boss_file, 0);
    for (;;) {
        encounter_pose_step_forward();
        controller_wait(4);
    }
}
