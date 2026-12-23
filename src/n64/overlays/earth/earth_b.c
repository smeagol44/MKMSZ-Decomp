#include "triples.h"
#include "damage.h"
#include "resource_calls.h"
#include "earth_monk.h"

/* Earth overlay functions (Task 8B W5). Names are analysis labels. */
extern int actor_top_fixed(Actor *);
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern int raw_file_load(int, void *);
extern byte field_8009F988[];
extern short field_800C255A;
extern byte *field_801AE470;
extern byte field_801AE580[];
extern u16 g_stage_selector;
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
extern void draw_load_wait_text(void), camera_shake_single_tick(void), reaction_hazard_hit(void), run_particle_emitter(void);
extern int animation_find_cursor_word(Controller *, int, int, int);
extern int scene_advance_from_source(int, int);
extern signed char sfx_pan_at_world_x(int);
extern void earth_run_encounter_gate(void), earth_player_crush_debris(void), earth_player_pose_on_pillar(void);
extern void earth_player_land_on_pillar(void), earth_player_platform_launch(void);

/* 0x48-byte records addressed through scene_objects. */
typedef struct {
    byte pad0[0xC];
    int fieldC, field10, field14;
    byte pad18[0x14];
    int field2C, field30, field34;
    short field38, field3A;
    byte pad3C[8];
    int field44;
} Record48;
/* 0xB8-byte records addressed through scene_floors. */
typedef struct {
    int field0, field4;
    byte pad8[8];
    short field10;
    byte pad12[6];
    short field18;
    byte pad1A[0x9E];
} RecordB8;
/* 0x3C-byte records addressed through scene_blocks. */
typedef struct {
    byte pad0[0x10];
    int field10;
    byte pad14[0x28];
} Record3C;
extern Record48 *scene_objects;
extern RecordB8 *scene_floors;
extern Record3C *scene_blocks;
extern u32 field_802E72C4;
extern ParticleEmitter field_802F5C98, field_802F5D18;
extern int field_802F59CC[], field_802F5A84[], field_802F5AC4[], field_802F5BBC[], field_802F5BF4[];
extern int field_802F5AB8, field_802F59D8, field_802F5AD0;
extern short field_802F5DD8[];

#define NEAR_X(n, d) (((player_actor->x >> 8) - scene_objects[n].field2C) >= 0                \
                         ? ((player_actor->x >> 8) - scene_objects[n].field2C) < (d)          \
                         : (scene_objects[n].field2C - (player_actor->x >> 8)) < (d))
#define ABS_X(n) ((player_actor->x >> 8) - scene_objects[n].field2C >= 0              \
                    ? (player_actor->x >> 8) - scene_objects[n].field2C                   \
                    : scene_objects[n].field2C - (player_actor->x >> 8))
#define NEAR_Y(n, d) (((player_actor->y >> 8) - scene_objects[n].field30) >= 0                \
                         ? ((player_actor->y >> 8) - scene_objects[n].field30) < (d)          \
                         : (scene_objects[n].field30 - (player_actor->y >> 8)) < (d))
#define LIFT_OVERLAP() ((actor_top_fixed(player_actor) - (player_actor->fieldD8 << 9))          \
                        - ((scene_objects[r[4]].field30 + 0x11) << 8))

void earth_run_pillar(void)
{
    u16 damage;
    int sp2C;
    int *tbl;
    int *r;
    int i, j, n, k, d;
    int left, right;
    int result;
    int dropped;
    int nine;
    int *p, *q;

    sp2C = 0;
    r = (int *)g_current_controller->args[6];
    damage = (difficulty + 2) * 4;
    if (r == field_802F5BBC || r == field_802F5BF4)
        controller_wait(0x3C);
    i = 3;
    left = scene_floors[r[1]].field0 + scene_floors[r[1]].field10;
    right = scene_floors[r[1]].field0 + scene_floors[r[1]].field18;
    if (r[3] != 0) {
        do {
            if (i == 4)
                i += !r[0];
            scene_objects[r[i]].field44 = 0;
            scene_objects[r[i]].fieldC = scene_objects[r[i]].field2C;
            scene_objects[r[i]].field10 = scene_objects[r[i]].field30;
            scene_objects[r[i]].field14 = scene_objects[r[i]].field34;
            i++;
        } while (r[i] != 0);
    }
    result = 0;
    if (r == field_802F59CC) {
        if (field_802F59D8 != 0) {
            int t = 0x1E; /* held in a register before the pointer setup, as in the ROM */

            p = &r[3];
            q = &field_802F5A84[3];
            do {
                scene_objects[*p].field44 = t;
                result = scene_advance_from_source(*p++, *q++);
            } while (*p != 0);
        }
        i = result;
        for (result = 0x15; result < i + 1; result++) {
            k = result - 0x15;
            scene_floors[r[1]].field4 += field_802F5DD8[k];
        }
        scene_blocks[r[2]].field10 += 0x200;
        controller_wait(0x3C);
        result = i;
        i = 3;
        n = r[3];
        do {
            if (NEAR_X(n, 0x190) && NEAR_Y(n, 0xC8)) {
                i = 0;
                for (j = 0; j < 3; j++)
                    if (controller_find_masked(j + 2, 0xFFFF))
                        i = 1;
            }
            controller_wait(1);
        } while (i);
        scene_blocks[r[2]].field10 -= 0x200;
    }
    i = 3;
    if (r == field_802F5AC4) {
        n = field_802F5AD0;
        do {
            if (NEAR_X(n, 0x190) && NEAR_Y(n, 0xC8)) {
                i = 0;
                for (j = 0; j < 3; j++)
                    if (controller_find_masked(j + 2, 0xFFFF))
                        i = 1;
            }
            controller_wait(1);
        } while (i);
        if ((short)g_stage_selector < 4) {
            controller_clone_alloc(0x15, draw_load_wait_text);
            controller_wait(4);
            arena_rewind((u32)field_801AE470);
            field_802E72C4 = arena_bump_alloc(file_unpacked_size(0x24));
            raw_file_load(0x24, (void *)field_802E72C4);
            field_802F5C98.countdown = 0x7FF0FFFF;
            field_800C255A = 0;
            field_802F5C98.threshold = 0;
            g_current_controller->arg0 = (int)&field_802F5C98;
            controller_clone_alloc(0x15, run_particle_emitter);
            field_802F5D18.countdown = 0x7FF0FFFF;
            field_802F5D18.threshold = 0;
            g_current_controller->arg0 = (int)&field_802F5D18;
            controller_clone_alloc(0x15, run_particle_emitter);
            g_current_controller->arg0 = 0;
            g_current_controller->records = (struct Pickup *)0x120E00;
            g_current_controller->args[0] = 0xF00;
            g_current_controller->args[1] = 0x12C00;
            controller_clone_alloc(0x50, earth_run_flying_monk);
            g_current_controller->arg0 = 1;
            g_current_controller->records = (struct Pickup *)0x17FF00;
            g_current_controller->args[0] = 0xF00;
            g_current_controller->args[1] = 0x12C00;
            controller_clone_alloc(0x52, earth_run_flying_monk);
            controller_clone_alloc(0x15, earth_run_encounter_gate);
        }
    }
    tbl = field_802F5A84;
    for (;;) {
        /* The ROM keeps this 9 in a long-lived register (t1) at the i != 9 test below. */
        nine = 9;
        if (sp2C && result == 1)
            controller_exit_current();
        i = 3;
        n = r[3];
        if (g_player_controller->action == 0x502)
            controller_exit_current();
        if ((result == scene_objects[tbl[3]].field3A - 1) | (result == 0)) {
            while (ABS_X(n) > 0x190 || !NEAR_Y(n, 0xC9))
                controller_wait(1);
        }
        if (r[0] != 0) {
            if (r[i] != 0) {
                p = &r[i];
                q = (int *)(i * 4 + (int)tbl);
                do {
                    result = scene_advance_from_source(*p++, *q++);
                } while (*p != 0);
            }
        } else {
            goto test;
            do {
                i += (i == 4);
                n = r[i];
                result = scene_advance_from_source(n, i != nine ? tbl[i] : field_802F5AB8);
                i++;
            test:;
            } while (r[i] != 0);
        }
        if (result == 0x15) {
            dropped = 0;
            gameplay_sfx_wrapper(0xA9, 0, sfx_pan_at_world_x(scene_objects[r[3]].field2C));
        }
        if (result == 0x2A)
            gameplay_sfx_wrapper(0xB2, 0, sfx_pan_at_world_x(scene_objects[r[3]].field2C));
        if (r[0] && result == 0x1D)
            gameplay_sfx_wrapper(0xA2, 0, sfx_pan_at_world_x(scene_objects[r[3]].field2C));
        if ((result >= 0x15 && result <= 0x1F) || result >= 0x2A) {
            k = result - 0x15;
            if (k >= 0xC)
                k = result - 0x1F;
            if ((player_actor->y >> 8) == scene_floors[r[1]].field4) {
                if (left < (player_actor->x >> 8) && (player_actor->x >> 8) < right)
                    player_actor->y += field_802F5DD8[k] << 8;
            }
            scene_floors[r[1]].field4 += field_802F5DD8[k];
        }
        if (result == 0x1F) {
            if (r[0] != 0) {
                g_current_controller->args[6] = 1;
                g_current_controller->args[7] = 1;
                controller_clone_alloc(0x15, camera_shake_single_tick);
            } else if ((player_actor->y >> 8) == scene_floors[r[1]].field4) {
                actor_set_input_map(player_actor, (int)field_8009F988);
                field_800BF308 = 1;
                actor_clear_motion(player_actor);
                g_player_controller->args[6] = (u32)r;
                g_player_controller->saved_entry = earth_player_platform_launch;
                install_action(g_player_controller, earth_player_platform_launch);
                if (r == field_802F5BBC || r == field_802F5BF4)
                    sp2C = 1;
                if (r[11] != 0) {
                    field_801AE580[r[1]] = 0;
                    controller_wait(0x3C);
                    field_801AE580[r[1]] = 1;
                }
            }
        }
        if (!sp2C) {
            if (left < (player_actor->x >> 8) && (player_actor->x >> 8) < right) {
                if (r[0] && !dropped && g_player_controller->field6B2 != 0 &&
                    actor_top_fixed(player_actor) - (player_actor->fieldD8 << 9) < (scene_objects[r[4]].field30 + 0x11) << 8) {
                    player_actor->y -= LIFT_OVERLAP();
                    player_actor->field3C -= LIFT_OVERLAP();
                    if ((int)player_actor->phase < 0)
                        player_actor->phase = 0;
                }
                if (!dropped && g_player_controller->field6B2 != 0 &&
                    (g_player_controller->action != 0x308 ||
                     ((d = animation_find_cursor_word(g_player_controller, 0, 0x1A, 2)) == -1 &&
                      animation_find_cursor_word(g_player_controller, 0, 0x1B, 2) == d)) &&
                    actor_bottom_fixed(player_actor) - (player_actor->fieldD8 << nine) > scene_floors[r[1]].field4 << 8) {
                    actor_clear_motion(player_actor);
                    player_actor->y = player_actor->field3C = scene_floors[r[1]].field4 << 8;
                    install_action(g_player_controller, earth_player_land_on_pillar);
                }
                if (r[0] && result >= 0x1D && result < 0x20) {
                    int dy = (player_actor->y >> 8) - scene_floors[r[1]].field4;
                    if (dy >= 0 ? dy < 0x190 : scene_floors[r[1]].field4 - (player_actor->y >> 8) < 0x190) {
                        if ((player_actor->x >> 8) > left + 0x32 && (player_actor->x >> 8) < right - 0x32) {
                            if (result >= 0x1D && result <= 0x1E &&
                                (player_actor->y >> 8) == scene_floors[r[1]].field4) {
                                actor_clear_motion(player_actor);
                                actor_set_input_map(player_actor, (int)field_8009F988);
                                field_800BF308 = 1;
                                g_player_controller->args[6] = result - 0x1C;
                                install_action(g_player_controller, earth_player_pose_on_pillar);
                            }
                            if (result == 0x1F) {
                                g_player_controller->args[1] = scene_floors[r[1]].field4 << 8;
                                install_action(g_player_controller, earth_player_crush_debris);
                                controller_exit_current();
                            }
                        } else {
                            g_player_controller->field6B2 = 1;
                            controller_apply_damage(g_player_controller, &damage);
                            g_player_controller->args[6] = scene_floors[r[1]].field0 << 8;
                            dropped = 1;
                            g_player_controller->saved_entry = reaction_hazard_hit;
                            actor_install_reaction((int)reaction_hazard_hit, g_player_controller);
                            pad_schedule_pulses(5, 0x3C, 6, 3, 0, 6, 5, 2);
                        }
                    }
                }
            }
        }
        controller_wait(1);
    }
}
