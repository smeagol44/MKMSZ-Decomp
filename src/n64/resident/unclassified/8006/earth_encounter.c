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
extern int earth_boss_active;
extern int field_8009F714;
extern Controller *earth_boss;
extern short loading_text_active;
extern byte *field_801114F0;
extern Controller *boss_controller;
extern short field_802C184C;
extern Actor *encounter_actor;
extern u32 flying_monk_file;
extern byte *earth_boss_file;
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
extern u16 health_by_kind[];
extern short field_800ED938;
extern short field_80111FD0;
extern short field_80112006;
extern short field_802C0F9C;
extern short field_802C1ACA;

void earth_boss_start(void)
{
    field_8009F714 = 1;
    earth_boss_active = 1;
    D_800C25A2 = 2;
    field_800ED938 = 0;
    earth_boss = g_current_controller;
    ((ActorEC *)player_actor)->draw_priority = -3;
    encounter_actor->yaw = 0;
    controller_clone_alloc(0x15, earth_boss_push_player_out);

    /* Earth stage startup preloads files 0x50 and 0x51 for selector 4. */
    if (g_stage_selector != 4) {
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        arena_rewind(flying_monk_file);
        earth_boss_setup_stub_b(8);
        earth_boss_setup_stub_a(9, field_802E7270);
        earth_boss_file = (byte *)arena_bump_alloc(file_unpacked_size(0x50));
        raw_file_load(0x50, earth_boss_file);
        field_801114F0 = (byte *)arena_bump_alloc(file_unpacked_size(0x51));
        raw_file_load(0x51, field_801114F0);
        loading_text_active = 0;
        controller_wait(2);
    }

    earth_boss->actor = encounter_actor;
    encounter_actor->kind = 0x1E;
    /* Same actor-indexed table as character_spawn.c. The preceding
     * assignment folds the lookup to the halfword at 800A5F90. */
    earth_boss->health = health_by_kind[encounter_actor->kind];
    encounter_actor->x = 0x205A52;
    encounter_actor->render |= 0x10;
    field_80112006 = 0;
    field_80111FD0 = 0;
    field_802C1ACA = 0;
    D_80111FF4 = 0;
    field_802C184C = 0;
    field_802C0F9C = 0;
    boss_controller = earth_boss;
    g_stage_selector = 4;
    encounter_actor->y = 0xF0000;
    ((ActorScale *)encounter_actor)->sy = 0xE0;
    ((ActorScale *)encounter_actor)->sx = 0xE0;
    encounter_actor->z = 0;
    encounter_actor->flags &= ~0x20;
    earth_boss->arg0 = -0x41D;
    earth_boss->args[0] = 0;
    earth_boss->args[1] = (u32) -D_800C25A2;

    earth_boss_pose->frame = 0;
    g_current_controller->action = 0x303;
    scene_select_pose_stream(earth_boss_file, 0);
    sfx_play_panned(0xAC, 6, sfx_pan_at_fixed_x(encounter_actor->x));
    RESUME_WITH_TARGET(earth_boss_run);
}
