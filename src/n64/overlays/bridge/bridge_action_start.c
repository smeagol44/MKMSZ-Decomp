#include "resource_calls.h"
#include "action_calls.h"
#include "restart.h"
extern byte D_802F220C;
extern u32 arena_bump_alloc(u32 size);
extern void arena_rewind(u32 payload);
extern int bridge_boss_file;
extern Controller *bridge_boss;
extern void controller_remove_masked(u16, u16);
extern int field_8009F714;
extern u16 health_by_kind[];
extern signed char field_800A0320;
extern int boss_min_x;
extern short loading_text_active;
extern void *grunt_shot_file;
extern Controller *boss_controller;
extern byte bridge_boss_active;
extern int boss_max_x;
extern Actor *bridge_boss_actor;
extern void draw_load_wait_text(void);
extern void remove_active_opponents(void);
extern void bridge_boss_turn(void);
extern void bridge_boss_push_player_out(void);
extern int raw_file_load(int id, void *dst);

typedef struct { u16 high, low; } Scale;

void bridge_boss_start(void)
{
    u32 animation;

    field_800A0320 = 1;
    controller_wait(2);
    bridge_boss_actor->kind = 0x22;
    g_current_controller->action = 0;
    field_8009F714 = 4;
    bridge_boss_active = 1;
    D_802F220C = 0;
    bridge_boss = g_current_controller;
    bridge_boss_actor->flags &= ~0x20;
    boss_min_x = bridge_boss_actor->x - 0x10000U;
    boss_max_x = bridge_boss_actor->x + 0xA5800U;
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
    animation = arena_bump_alloc(file_unpacked_size(0x2D));
    bridge_boss_file = animation;
    raw_file_load(0x2D, (void *)animation);
    g_current_controller->actor = bridge_boss_actor;
    bridge_boss->health = health_by_kind[bridge_boss_actor->kind];
    loading_text_active = 0;
    boss_controller = bridge_boss;
    ((Scale *)&bridge_boss_actor->scale)->high =
        ((Scale *)&bridge_boss_actor->scale)->low = 0x80;
    bridge_boss_actor->z = 0;
    bridge_boss_actor->render |= 0x10;
    player_actor->draw_priority = 0x3C;
    bridge_boss->arg0 = -0x1165;
    bridge_boss->args[0] = 0xA;
    bridge_boss->args[1] = -6U;
    bridge_boss_actor->yaw = 0;
    /* The stock setup clears Z a second time before the clone. */
    bridge_boss_actor->z = 0;
    controller_clone_alloc(0x18, bridge_boss_push_player_out);
    RESUME_WITH_TARGET(bridge_boss_turn);
}
