#include "resource_calls.h"
#include "action_calls.h"
#include "restart.h"
extern byte D_802F220C;
extern u32 arena_bump_alloc(u32 size);
extern void arena_rewind(u32 payload);
extern int bridge_802F2214;
extern Controller *bridge_802F2228;
extern void controller_remove_masked(u16, u16);
extern int field_8009F714;
extern u16 field_800A5F54[];
extern signed char field_800A0320;
extern int field_800BF358;
extern short field_800C255A;
extern void *field_80111528;
extern Controller *field_801AE548;
extern byte field_802C0C80;
extern int field_802C1928;
extern Actor *field_802C19C8;
extern void draw_load_wait_text(void);
extern void remove_active_opponents(void);
extern void func_802F059C(void);
extern void bridge_boss_push_player_out(void);
extern int raw_file_load(int id, void *dst);

typedef struct { u16 high, low; } Scale;

void bridge_boss_start(void)
{
    u32 animation;

    field_800A0320 = 1;
    controller_wait(2);
    field_802C19C8->field78 = 0x22;
    g_current_controller->action = 0;
    field_8009F714 = 4;
    field_802C0C80 = 1;
    D_802F220C = 0;
    bridge_802F2228 = g_current_controller;
    field_802C19C8->flags &= ~0x20;
    field_800BF358 = field_802C19C8->x - 0x10000U;
    field_802C1928 = field_802C19C8->x + 0xA5800U;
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
    animation = arena_bump_alloc(file_unpacked_size(0x2D));
    bridge_802F2214 = animation;
    raw_file_load(0x2D, (void *)animation);
    g_current_controller->actor = field_802C19C8;
    bridge_802F2228->field654 = field_800A5F54[field_802C19C8->field78];
    field_800C255A = 0;
    field_801AE548 = bridge_802F2228;
    ((Scale *)&field_802C19C8->scale)->high =
        ((Scale *)&field_802C19C8->scale)->low = 0x80;
    field_802C19C8->z = 0;
    field_802C19C8->render |= 0x10;
    player_actor->fieldEC = 0x3C;
    bridge_802F2228->arg0 = -0x1165;
    bridge_802F2228->args[0] = 0xA;
    bridge_802F2228->args[1] = -6U;
    field_802C19C8->fieldAE = 0;
    /* The stock setup clears Z a second time before the clone. */
    field_802C19C8->z = 0;
    controller_clone_alloc(0x18, bridge_boss_push_player_out);
    RESUME_WITH_TARGET(func_802F059C);
}
