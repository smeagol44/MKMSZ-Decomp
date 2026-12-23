#include "resource_calls.h"
#include "encounter_pose.h"
#include "action_calls.h"
#include "restart.h"

/* Local halfword views for the Earth encounter. The stock stores to actor
 * +88 and +8A are separate. Player +EC receives a signed -3. */
typedef struct { byte pad[0x88]; short sx, sy; } ActorScale;
typedef struct { byte pad[0xEC]; short draw_priority; } ActorEC;
extern short D_800C25A2;
extern short D_80111FF4;
extern u32 arena_bump_alloc(u32 size);
extern void arena_rewind(u32 payload);
extern int field_8009A8D8;
extern int field_8009F714;
extern Controller *field_800C11CC;
extern short field_800C255A;
extern byte *field_801114F0;
extern Controller *field_801AE548;
extern short field_802C184C;
extern Actor *field_802C1900;
extern u32 field_802E72C4;
extern byte *field_802E829C;
extern int field_802E7270;
extern void draw_load_wait_text(void);
extern void earth_boss_setup_stub_a(int, int);
extern void earth_boss_setup_stub_b(int);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_select_pose_stream(byte *base, int index);
extern void earth_boss_run(void);
extern void earth_boss_push_player_out(void);
extern short g_stage_selector;
extern int raw_file_load(int id, void *dst);
extern u16 field_800A5F54[];
extern short field_800ED938;
extern short field_80111FD0;
extern short field_80112006;
extern short field_802C0F9C;
extern short field_802C1ACA;

void earth_boss_start(void)
{
    field_8009F714 = 1;
    field_8009A8D8 = 1;
    D_800C25A2 = 2;
    field_800ED938 = 0;
    field_800C11CC = g_current_controller;
    ((ActorEC *)player_actor)->draw_priority = -3;
    field_802C1900->yaw = 0;
    controller_clone_alloc(0x15, earth_boss_push_player_out);

    /* Earth stage startup preloads files 0x50 and 0x51 for selector 4. */
    if (g_stage_selector != 4) {
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        arena_rewind(field_802E72C4);
        earth_boss_setup_stub_b(8);
        earth_boss_setup_stub_a(9, field_802E7270);
        field_802E829C = (byte *)arena_bump_alloc(file_unpacked_size(0x50));
        raw_file_load(0x50, field_802E829C);
        field_801114F0 = (byte *)arena_bump_alloc(file_unpacked_size(0x51));
        raw_file_load(0x51, field_801114F0);
        field_800C255A = 0;
        controller_wait(2);
    }

    field_800C11CC->actor = field_802C1900;
    field_802C1900->kind = 0x1E;
    /* Same actor-indexed table as character_spawn.c. The preceding
     * assignment folds the lookup to the halfword at 800A5F90. */
    field_800C11CC->health = field_800A5F54[field_802C1900->kind];
    field_802C1900->x = 0x205A52;
    field_802C1900->render |= 0x10;
    field_80112006 = 0;
    field_80111FD0 = 0;
    field_802C1ACA = 0;
    D_80111FF4 = 0;
    field_802C184C = 0;
    field_802C0F9C = 0;
    field_801AE548 = field_800C11CC;
    g_stage_selector = 4;
    field_802C1900->y = 0xF0000;
    ((ActorScale *)field_802C1900)->sy = 0xE0;
    ((ActorScale *)field_802C1900)->sx = 0xE0;
    field_802C1900->z = 0;
    field_802C1900->flags &= ~0x20;
    field_800C11CC->arg0 = -0x41D;
    field_800C11CC->args[0] = 0;
    field_800C11CC->args[1] = (u32) -D_800C25A2;

    field_8010BCA0->frame = 0;
    g_current_controller->action = 0x303;
    scene_select_pose_stream(field_802E829C, 0);
    sfx_play_panned(0xAC, 6, sfx_pan_at_fixed_x(field_802C1900->x));
    RESUME_WITH_TARGET(earth_boss_run);
}
