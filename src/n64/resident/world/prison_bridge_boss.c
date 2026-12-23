/* Boss shared by the Prison and Bridge encounters. */
#include "action_calls.h"
#include "resource_calls.h"
#include "encounter_pose.h"
#include "experience.h"
#include "pickup.h"
#include "damage.h"
#include "restart.h"
#include "actors.h"
#include "stage_sound.h"

extern void prison_bridge_boss_apply_damage(int amount);
extern void prison_bridge_boss_heavy_hit(void);
extern short field_800C11BE;
/* Global code that touches overlay data only for the overlay of the current
 * stage: stage 4 is Prison and stage 8 is Bridge (config/pickups.tsv). */
extern Pickup prison_records[];
extern Pickup bridge_records[];
extern byte bridge_802F221E;
extern byte bridge_802F2224;
extern int bridge_802F1E64;
extern void prison_802ED57C(void);
extern void prison_802F1D34(void);
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern void controller_remove_masked(u16, u16);
extern byte input_map_empty[];
extern byte decode_memory[];
extern byte *decode_buffer;
extern byte field_800A4CF0[];
extern Controller *prison_bridge_boss;
extern Controller *boss_controller;
extern short loading_text_active;
extern short view_limits_locked;
/* Indexed views of two words of the 80111E08 block; GCC 2.7.2 then keeps the
 * original store order around the actor loads. */
extern int trigger_window_x_mode[];
extern int trigger_window_words[];
extern int gameplay_hold;
extern int trigger_window_fade_step;
extern int trigger_window_min_x[3];
extern int trigger_window_max_x;
extern int prison_bridge_boss_active;
extern int prison_bridge_boss_file;
extern int stage_id;
extern void *grunt_shot_file;
extern void *bridge_dropped_weapon_file;
extern u32 prison_dropped_weapon_file;
extern signed char field_800A0320;
extern byte field_800C2402;
extern Actor *encounter_actor;
extern u16 g_stage_selector;
extern void draw_load_wait_text(void);
extern void camera_shake_single_tick(void);
extern int raw_file_load(int, void *);
extern void scene_select_pose_stream(int, int);
extern void enemy_command_interpret(void);
extern void pickup_presentation_spawn(void);
extern void sfx_stop_descriptor(int);
extern void scene_play_poses_forward(void);
extern void run_encounter_effect_sequence(void);
extern EncounterRegion D_800A4D80[];
extern void D_8004F280(void);
extern EncounterRegion D_800A4D38[];
extern void D_8004EDB8(void);
extern EncounterRegion D_800A4D50[];
extern EncounterRegion D_800A4D68[];
extern void D_8004F468(void);
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void prison_bridge_boss_mirror(void);
extern void prison_bridge_boss_run(void);
extern void prison_bridge_boss_low_strike(void);
extern void prison_bridge_boss_quick_strike(void);
extern void prison_bridge_boss_stand(void);
extern void prison_bridge_boss_approach(void);
extern void prison_bridge_boss_decide(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))
extern EncounterRegion D_800A4DC8[];
extern void scene_play_poses_backward(void);
extern void controller_wait(int);
extern int boss_min_x;
extern int boss_max_x;
extern void sfx_play_panned(int slot, int arg, int value);
/* At 8006E060 there is no argument setup. 8006E15C replaces a0 at
 * 8006E160 without reading it. */
extern void call_8006E15C_no_args(void);
#define DISTANCE() ABS(player_actor->x - encounter_actor->x)
#define CAN_RESTART() (ABS(distance) < 0x168F8 && g_player_controller->airborne_ticks && \
    (((int)player_actor->velocity_x > 0 && (encounter_actor->render & 0x10)) || \
     ((int)player_actor->velocity_x < 0 && !(encounter_actor->render & 0x10))) && \
    random_permille((1000 - (short)prison_bridge_boss->health * 10) >> 1) == 0x8000)
struct Img;
extern int field_802C1010;
extern void queue_texture_frame(byte *);
extern void index_texture_frames(struct Img **);
extern void wess_stop_tag(int);

void prison_bridge_boss_animate_texture(void)
{
    struct Img *frames[3];
    StageSound sound;
    short i;

    index_texture_frames(frames);
    if (encounter_actor->kind == 0x20) {
        for (;;) {
            if (field_802C1010) {
                for (i = 0; i < 3; i++) {
                    queue_texture_frame((byte *)frames[i]);
                    controller_wait(2);
                }
                field_802C1010 = 0;
            } else {
                controller_wait(2);
            }
        }
    }
    while (encounter_actor->z) controller_wait(2);
    sound.trigger.flags = 0;
    sfx_play_tagged(0x12F, 0x31, sfx_pan_at_fixed_x(encounter_actor->x), &sound.trigger);
    while (prison_bridge_boss_active && *(short *)&prison_bridge_boss->health) {
        for (i = 0; i < 3; i++) {
            queue_texture_frame((byte *)frames[i]);
            controller_wait(2);
        }
        sound.trigger.pan = sfx_pan_at_fixed_x(encounter_actor->x);
        wess_queue_tag_update(0x31, &sound);
    }
    wess_stop_tag(0x31);
    controller_exit_current();
}

void prison_bridge_boss_light_hit(void)
{
    prison_bridge_boss->action = 0x701;
    if ((u16)actor_faces_player() == 0x4000) prison_bridge_boss_mirror();
    prison_bridge_boss_apply_damage(1);
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 3 : 4, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 0x20D : 0x20E, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    if (random_permille(500) == 0x8000)
        prison_bridge_boss_low_strike();
    else
        prison_bridge_boss_quick_strike();
    RESUME(prison_bridge_boss_run);
}

void prison_bridge_boss_strong_hit(void)
{
    field_800C11BE = -2;
    prison_bridge_boss_apply_damage(0xA);
    prison_bridge_boss_heavy_hit();
}

void prison_bridge_boss_defeated(void)
{
    int x;
    void *buffer;
    award_scaled_experience(prison_bridge_boss, 100);
    gameplay_hold = 1;
    actor_set_input_map(player_actor, (int)input_map_empty);
    trigger_window_x_mode[0] = 1;
    x = encounter_actor->x;
    special_lock = 1;
    view_limits_locked = 1;
    trigger_window_fade_step = 8;
    trigger_window_words[0] = 0;
    trigger_window_min_x[0] = x;
    trigger_window_max_x = x;
    if (stage_id == 8) {
        bridge_802F1E64 = 0;
        sfx_stop_descriptor(0x211);
    }
    field_800C2402 = 12;
    prison_bridge_boss->action = 0x503;
    g_current_controller->arg0 = (int)field_800A4CF0;
    controller_clone_alloc(0x15, run_encounter_effect_sequence);
    while (field_800C2402) controller_wait(2);
    g_current_controller->args[6] = 1;
    g_current_controller->args[7] = 3;
    controller_clone_alloc(0x15, camera_shake_single_tick);
    gameplay_sfx_wrapper(0x229, 0, 0x3F);
    scene_select_pose_stream(prison_bridge_boss_file, 7);
    prison_bridge_boss_pose->frame = 0;
    scene_play_poses_forward();
    view_limits_locked = 0;
    trigger_window_x_mode[0] = 0;
    trigger_window_words[0] = 0;
    prison_bridge_boss_active = 0;
    if (stage_id == 4) {
        prison_records[2].parameter &= ~0x8000;
        prison_records[2].x = encounter_actor->x;
    }
    if (stage_id == 8) {
        switch (bridge_802F221E) {
        case 1:
            g_stage_selector = 4;
            bridge_802F2224 |= 1;
            gameplay_sfx_wrapper(0x3B, 0, 0);
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            bridge_records[1].parameter &= ~0x8000;
            bridge_records[1].x = encounter_actor->x;
            break;
        case 2:
            g_stage_selector = 6;
            bridge_802F2224 |= 2;
            gameplay_sfx_wrapper(0x3B, 0, 0);
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            bridge_records[3].parameter &= ~0x8000;
            bridge_records[3].x = encounter_actor->x;
            break;
        case 3:
            g_stage_selector = 8;
            bridge_802F2224 |= 4;
            gameplay_sfx_wrapper(0x3B, 0, 0);
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            bridge_records[2].parameter &= ~0x8000;
            bridge_records[2].x = encounter_actor->x;
            break;
        }
        controller_wait(180);
    }
    encounter_actor->flags |= 0x20;
    if (stage_id == 4) actor_list_remove(encounter_actor, &active_actors);
    scene_select_pose_stream(prison_bridge_boss_file, 0);
    prison_bridge_boss_pose->frame = 0;
    encounter_pose_step_forward();
    boss_controller = 0;
    controller_wait(4);
    controller_wait(60);
    arena_rewind(prison_bridge_boss_file);
    if (stage_id == 4) {
        decode_buffer = decode_memory;
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        prison_dropped_weapon_file = arena_bump_alloc(file_unpacked_size(0x90));
        raw_file_load(0x90, (void *)prison_dropped_weapon_file);
        buffer = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
        grunt_shot_file = buffer;
        raw_file_load(0x8E, buffer);
        prison_802ED57C();
        controller_clone_alloc(0x70, enemy_command_interpret);
        loading_text_active = 0;
        prison_802F1D34();
        g_stage_selector = 10;
    }
    if (stage_id == 8) {
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        buffer = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
        grunt_shot_file = buffer;
        raw_file_load(0x8E, buffer);
        buffer = (void *)arena_bump_alloc(file_unpacked_size(0x91));
        bridge_dropped_weapon_file = buffer;
        raw_file_load(0x91, buffer);
        controller_remove_masked(0x18, 0xFFFF);
        controller_clone_alloc(0x70, enemy_command_interpret);
        loading_text_active = 0;
    }
    field_800A0320 = 0;
    gameplay_hold = 0;
    trigger_window_fade_step = 0x40;
    controller_wait(4);
    controller_exit_current();
}

void prison_bridge_boss_stand(void)
{
    Controller *c;
    if (g_current_controller->action == 0x305 && (actor_faces_player() & 0xFFFF) == 0x8000) {
        scene_select_pose_stream(prison_bridge_boss_file, 2);
        prison_bridge_boss_pose->frame = 6;
        scene_play_poses_backward();
    }
    c = g_current_controller;
    if (c->action != 0x303) {
        prison_bridge_boss_pose->frame = 0;
        c->action = 0x303;
        scene_select_pose_stream(prison_bridge_boss_file, 0);
    } else {
        encounter_pose_step_forward();
        controller_wait(4);
    }
}

void prison_bridge_boss_approach(void)
{
    byte unused[0x10]; /* Reserved between argument area and saved registers. */
    int distance, step;
    register int previous __asm__("$17");
    int frame;
    /* 8006DE5C and 8006DE78 can test s1 before the first frame step. */
    __asm__("" : "=r"(previous));
    frame = previous;

    step = prison_bridge_boss->arg0;
    distance = DISTANCE();
    if (CAN_RESTART())
        goto restart;
    if (distance > 0xF0A5) {
        g_current_controller->action = 0x305;
        prison_bridge_boss_pose->frame = 0;
        scene_select_pose_stream(prison_bridge_boss_file, 2);
        while ((distance > 0x7DE4 ||
                ((g_player_controller->action != 0x210) & (g_player_controller->action != 0x215))) &&
               (DISTANCE() > 0xF0A5 || frame != 37) &&
               (actor_faces_player() & 0xFFFF) == 0x8000) {
            if ((frame == 17) | (frame == 33)) {
                sfx_play_panned(0x208, 0, sfx_pan_at_fixed_x(encounter_actor->x));
                sfx_play_panned(0x22D, 0, sfx_pan_at_fixed_x(encounter_actor->x));
            }
            frame = encounter_pose_step_forward();
            if (frame == 37)
                prison_bridge_boss_pose->frame = 5;
            if ((u32)(frame - 6) < 11 || (u32)(frame - 22) < 11) {
                if (step < 0 && encounter_actor->x + step < boss_min_x) {
                    encounter_actor->x = boss_min_x;
                    return;
                }
                if (step > 0 && encounter_actor->x + step > boss_max_x) {
                    encounter_actor->x = boss_max_x;
                    return;
                }
                encounter_actor->x += step;
            }
            if (CAN_RESTART()) {
restart:
                call_8006E15C_no_args();
                RESUME_WITH_TARGET(prison_bridge_boss_run);
                return;
            }
            controller_wait(2);
            distance = DISTANCE();
        }
    }
}

void prison_bridge_boss_guard_above(short state)
{
    int frame = 0, flag = 0, count = 0;
    u32 *stream, word;
    g_current_controller->action = 0x700;
    scene_select_pose_stream(prison_bridge_boss_file, 8);
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    gameplay_sfx_wrapper(0x209, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    do {
        if (!flag) {
            if (frame < 3)
                frame = encounter_pose_step_forward();
            else
                count++;
        } else
            frame = encounter_pose_step_reverse();
        if (count > 60 || !g_player_controller->airborne_ticks) flag = 1;
        if (flag && g_player_controller->airborne_ticks) {
            flag = 0;
            count = 0;
        }
        controller_wait(2);

    } while ((!flag && frame < (int)(word = stream[1], SWAP32(word)) - 1) || (flag && frame >= 2));
}

void prison_bridge_boss_low_strike(void)
{
    u16 damage;
    int triggered = 0, frame;
    u32 *stream, word;
    damage = 8;
    scene_select_pose_stream(prison_bridge_boss_file, 10);
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if ((!triggered) & (frame < 5) &&
            encounter_test_pose_region(D_800A4D38, 0) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            triggered = 1;
            g_player_controller->args[6] = encounter_actor->x;
            g_player_controller->saved_entry = D_8004EDB8;
            actor_install_reaction((int)D_8004EDB8, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}

void prison_bridge_boss_quick_strike(void)
{
    u16 damage;
    int triggered = 0, frame;
    u32 *stream, word;
    damage = 8;
    scene_select_pose_stream(prison_bridge_boss_file, 9);
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if ((!triggered) & (frame < 5) &&
            encounter_test_pose_region(D_800A4D50, 0) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            triggered = 1;
            g_player_controller->args[6] = encounter_actor->x;
            g_player_controller->saved_entry = D_8004EDB8;
            actor_install_reaction((int)D_8004EDB8, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}

void prison_bridge_boss_side_strike(void)
{
    u16 damage;
    int triggered = 0, frame;
    u32 *stream, word;
    damage = 16;
    scene_select_pose_stream(prison_bridge_boss_file, 13);
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 11)) && frame < 14 &&
            encounter_test_pose_region(D_800A4D68, 0) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            triggered = 1;
            g_player_controller->args[6] = encounter_actor->x;
            g_player_controller->args[7] = 0;
            g_player_controller->saved_entry = D_8004F468;
            actor_install_reaction((int)D_8004F468, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}

void prison_bridge_boss_long_strike(void)
{
    u16 damage;
    int triggered = 0, frame;
    u32 *stream, word;
    damage = 16;
    scene_select_pose_stream(prison_bridge_boss_file, 8);
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 14)) && frame < 17 &&
            encounter_test_pose_region(D_800A4D80, 0) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            triggered = 1;
            g_player_controller->args[6] = encounter_actor->x;
            g_player_controller->saved_entry = D_8004F280;
            actor_install_reaction((int)D_8004F280, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}

void prison_bridge_boss_reach_strike(void)
{
    u16 damage;
    int triggered = 0, frame;
    u32 *stream, word;
    damage = 16;
    scene_select_pose_stream(prison_bridge_boss_file, 12);
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 12)) && frame < 17 &&
            encounter_test_pose_region(frame == 12 ? D_800A4DC8 : D_800A4DC8 + 1, 0) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            triggered = 1;
            g_player_controller->args[6] = encounter_actor->x;
            g_player_controller->args[7] = 1;
            g_player_controller->saved_entry = D_8004F468;
            actor_install_reaction((int)D_8004F468, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)((((word & 0xff000000) >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word & 0xff) << 24)) -
                           1));
}

void prison_bridge_boss_mirror(void)
{
    Actor *a = encounter_actor;
    a->yaw ^= 0x800;
    a->render ^= 0x10;
    if (a->render & 0x10)
        player_actor->draw_priority = 0x3C;
    else
        player_actor->draw_priority = 0x32;
    prison_bridge_boss->arg0 = -prison_bridge_boss->arg0;
}

void prison_bridge_boss_run(void)
{
    prison_bridge_boss_stand();
    if ((u16)actor_faces_player() == 0x4000) {
        g_current_controller->action = 0x300;
        scene_select_pose_stream(prison_bridge_boss_file, 3);
        gameplay_sfx_wrapper(0x209, 0, sfx_pan_at_fixed_x(encounter_actor->x));
        prison_bridge_boss_pose->frame = 0;
        if (!encounter_play_turn()) prison_bridge_boss_mirror();
        RESUME_WITH_TARGET(prison_bridge_boss_run);
    }
    while (prison_bridge_boss->args[0] || g_player_controller->action == 0x502) {
        encounter_pose_step_forward();
        prison_bridge_boss->args[0]--;
        controller_wait(4);
    }
    prison_bridge_boss_approach();
    prison_bridge_boss_decide();
    RESUME_WITH_TARGET(prison_bridge_boss_run);
}

void prison_bridge_boss_push_player_out(void)
{
    int dx;
    u16 action;
    while (prison_bridge_boss_active) {
        dx = encounter_actor->x - player_actor->x;
        if (ABS(dx) < 24000) {
            action = g_player_controller->action;
            if ((action != 0x210) & (action != 0x215) && action != 0x503) {
                if (dx > 0)
                    player_actor->x -= 24000 - dx;
                else
                    player_actor->x += 24000 + dx;
                player_actor->velocity_x = 0;
            }
        }
        controller_wait(2);
    }
    controller_exit_current();
}
