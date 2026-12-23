/* Earth boss: start, grab and heavy hits. */
#include "action_calls.h"
#include "restart.h"
#include "encounter_pose.h"
#include "resource_calls.h"
#include "earth_regions.h"

extern Controller *earth_boss;
extern short field_802C184C;
extern int earth_boss_file;
extern Actor *encounter_actor;
extern u16 health_by_kind[];
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int);
extern void scene_play_poses_forward(void);
extern void earth_boss_apply_damage(int);
extern void earth_boss_mirror(void);
extern EncounterPose *earth_boss_pose;
extern void earth_boss_run(void);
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
extern short loading_text_active;
extern byte *field_801114F0;
extern Controller *boss_controller;
extern u32 flying_monk_file;
extern int field_802E7270;
extern void draw_load_wait_text(void);
extern void earth_boss_setup_stub_a(int, int);
extern void earth_boss_setup_stub_b(int);
extern void sfx_play_panned(int slot, int arg, int value);
extern void earth_boss_push_player_out(void);
extern short g_stage_selector;
extern int raw_file_load(int id, void *dst);
extern short field_800ED938;
extern short field_80111FD0;
extern short field_80112006;
extern short field_802C0F9C;
extern short field_802C1ACA;
extern byte input_map_empty[];
extern int game_clock;
extern void earth_boss_held_player_pose(void);
extern void earth_player_throw_reaction(void);
extern EncounterRegion field_800A4C50[];
#define SWAP32(x) (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | ((x) << 24))
#define MIRRORED() (encounter_actor->render & 0x10)
#define SCALED(word) ((u32)((int)((u32)(word) * 0xE0) >> 8) << 8)
extern short D_800C114E;
extern void camera_shake_unit_amplitude(void);
extern void earth_boss_guard_above(void);
extern void earth_boss_step_dust(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))

void earth_boss_grab(void)
{
    int caught = 0, frame;
    /* Keep the original nonzero test in both loop delay slots. */
    register int reverse __asm__("$17") = 0;
    u32 *stream, word;

    field_802C1ACA = game_clock;
    scene_select_pose_stream(earth_boss_file, 9);
    stream = (u32 *)g_current_controller->stream;
    earth_boss_pose->frame = 0;
    do {
        if (!reverse)
            frame = encounter_pose_step_forward();
        else
            frame = encounter_pose_step_reverse();
        if ((!caught) & (frame == 19))
            reverse = 1;
        if (((!caught) & (frame >= 15)) && frame < 19 &&
            earth_test_pose_region(field_800A4C50) == 0x8000) {
            reverse = 0;
            actor_set_input_map(player_actor, (int)input_map_empty);
            special_lock = 1;
            caught = 1;
            sfx_play_panned(0xAC, 6, sfx_pan_at_fixed_x(encounter_actor->x));
            if (MIRRORED())
                player_actor->draw_offset_y = -10;
            else
                player_actor->draw_offset_y = 5;
            if (player_actor->render & 0x10) {
                player_actor->render ^= 0x30;
                if (!MIRRORED())
                    player_actor->draw_offset_y = -210;
                else
                    player_actor->draw_offset_y = -225;
            }
            player_actor->roll = 0x400;
            install_action(g_player_controller, earth_boss_held_player_pose);
            g_player_controller->airborne_ticks = 1;
            player_actor->draw_priority = 10;
        }
        if ((caught != 0) & (frame < 45)) {
            u32 offset, x;
            /* EncounterPose 14 supplies the same scaled anchor as the collision test.
             * The throw stores both copies of each position. */
            player_actor->x = player_actor->previous_x =
                (offset = SCALED(earth_boss_pose[14].x), x = encounter_actor->x,
                 !MIRRORED() ? x - offset : offset + x);
            player_actor->y = player_actor->previous_y = SCALED(earth_boss_pose[14].y) + encounter_actor->y;
            if (frame < 38)
                player_actor->roll += MIRRORED() ? 0x3A : -0x3A;
            if (frame >= 42)
                player_actor->roll += MIRRORED() ? -0x2AA : 0x2AA;
            if (frame == 44) {
                g_player_controller->args[6] = 1;
                g_player_controller->saved_entry = earth_player_throw_reaction;
                actor_install_reaction((int)earth_player_throw_reaction, g_player_controller);
            }
        }
        controller_wait(2);
    } while ((!reverse && frame < (int)(word = stream[1], SWAP32(word) - 1)) ||
             ((reverse != 0) & (frame >= 2)));
    if (caught)
        earth_boss->args[0] = 15;
}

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

/* A lethal transfer can leave before the 0x503 state is installed. */
void earth_boss_lift_reaction(void)
{
    if ((short)health_by_kind[encounter_actor->kind] >> 2 < (short)earth_boss->health)
        field_802C184C = 0;
    if ((u16)actor_faces_player() == 0x4000) earth_boss_mirror();
    earth_boss_apply_damage(20);
    earth_boss->action = 0x503;
    gameplay_sfx_wrapper(0x14, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    gameplay_sfx_wrapper(0xAE, 6, sfx_pan_at_fixed_x(encounter_actor->x));
    scene_select_pose_stream(earth_boss_file, 0x12);
    earth_boss_pose->frame = 0;
    scene_play_poses_forward();
    RESUME_WITH_TARGET(earth_boss_run);
}

void earth_boss_heavy_hit(void)
{
    int step = 0x6AA;
    int sound, frame;
    u32 *stream, word;

    if (field_802C184C) {
        if (random_permille(500) == 0x8000)
            sound = 3;
        else
            sound = 4;
        sfx_play_panned(sound, 0, sfx_pan_at_fixed_x(encounter_actor->x));
        earth_boss_guard_above();
    } else {
        field_802C184C++;
        if ((actor_faces_player() & 0xFFFF) == 0x4000)
            earth_boss_mirror();
        earth_boss_apply_damage(5);
        earth_boss->action = 0x503;
        if (earth_boss->arg0 > 0)
            step = -0x6AA;
        sfx_play_panned(0x14, 0, sfx_pan_at_fixed_x(encounter_actor->x));
        sfx_play_panned(0xAE, 6, sfx_pan_at_fixed_x(encounter_actor->x));
        scene_select_pose_stream(earth_boss_file, 17);
        earth_boss_pose->frame = 0;
        stream = (u32 *)g_current_controller->stream;
        do {
            frame = encounter_pose_step_forward();
            if ((frame == 15) | (frame == 35)) {
                g_current_controller->actor = (Actor *)1;
                g_current_controller->args[6] = 1;
                controller_clone_alloc(0x15, camera_shake_unit_amplitude);
                sfx_play_panned(0xBB, 0, sfx_pan_at_fixed_x(encounter_actor->x));
                if (frame == 35)
                    g_current_controller->args[6] = 6;
                else
                    g_current_controller->args[6] = 11;
                controller_clone_alloc(0x15, earth_boss_step_dust);
                g_current_controller->actor = encounter_actor;
            }
            if (frame >= 5 &&
                (ABS(((encounter_actor->x + step) >> 8) - scene_objects[D_800C114E].x) > 0xA6 ||
                 scene_objects[D_800C114E].y <
                    ((int)(SCALED(earth_boss_pose[1].y) + encounter_actor->y) >> 8) - 20)) {
                int x = encounter_actor->x + step;
                if ((u32)x - 0x1B125B <= 0x83CA4)
                    encounter_actor->x = x;
            }
            controller_wait(2);
            word = stream[1];
        } while (frame < (int)(SWAP32(word) - 1));
    }
    RESUME_WITH_TARGET(earth_boss_run);
}
