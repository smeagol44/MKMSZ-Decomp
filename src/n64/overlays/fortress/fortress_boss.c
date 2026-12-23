#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"
#include "triples.h"
#include "trigger_switch.h"
#include "stage_sound.h"

extern byte D_8009A8E0;
extern short D_802F1778;
extern void controller_remove_masked(u16, u16);
extern short view_limits_locked;
extern int gameplay_hold;
extern Controller *boss_controller;
extern byte music_track_params[];
extern Actor *encounter_actor;
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
extern int actor_faces_player(void);
extern void continue_panel_run(void), transition_to_mapped_stage(void), camera_shake_unit_amplitude(void);
extern void reaction_hazard_launch_two_ways(void), screen_flash_process(void);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_play_poses_backward(void), scene_play_poses_forward(void), scene_select_pose_stream(byte *, int);
extern void wess_play_tagged_event_with_params(int, int, int), wess_stop_tag(int);
extern void fortress_push_player_from_boss(void);
extern int fortress_test_boss_hit(EncounterRegion *);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern byte *pickup_resources;
extern void player_set_horizontal_velocity(byte *, u32);
extern int texture_acquire(short, short);
extern void texture_release(int);
extern void fortress_run_exit_gate(void), fortress_back_player_to_limit(void);
extern EncounterPose *fortress_boss_pose;
extern short shinnok_health[];
extern signed char field_80111C6C;
extern byte field_802F1330;

extern ParticleEmitter field_802F1600, field_802F1680;
extern EncounterRegion field_802F1700[], field_802F1718[];
extern byte *fortress_boss_file;
extern short field_802F177A;

#define BOSS encounter_actor
#define SELF g_current_controller
#define PLAYER g_player_controller
#define WINDOW trigger_window
#define STREAM ((u32 *)SELF->stream)
#define SWAP32(x) (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | ((x) << 24))
/* The frame count is little-endian. Keep the count in a local before
 * the final signed frame comparison. */
static __inline__ int before_last(u32 *p, short frame)
{
    int count = SWAP32(p[1]);
    return frame < count - 1;
}
#define SET_END_FRAME() { \
    int count = SWAP32(STREAM[1]); \
    fortress_boss_pose->frame = count; \
}

#define PLAY_SOUND(id) { \
    D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15; \
    D_802C1188.trigger.control15 = 1; \
    sfx_play_tagged(id, 0, sfx_pan_at_fixed_x(BOSS->x), &D_802C1188.trigger); \
}

#define STRIKE(type) { \
    int x; \
    controller_apply_damage(PLAYER, &damage); \
    x = BOSS->x; \
    hit = type; \
    PLAYER->saved_entry = reaction_hazard_launch_two_ways; \
    PLAYER->args[6] = x; \
    actor_install_reaction((int)reaction_hazard_launch_two_ways, PLAYER); \
}

void fortress_run_amulet_boss(void)
{
    u16 damage = (difficulty + 2) * 14;
    Actor *actor = SELF->actor;
    short frame;
    u32 *stream;
    int hit, target, step;

    hit = 0;
    controller_remove_masked(0x70, 0xFFFF);
    SELF->type = 0x57;
    field_802F1680.threshold = 0;
    field_802F1600.threshold = 0;
    WINDOW.x_mode = 1;
    WINDOW.min_x = WINDOW.max_x = SELF->actor->x;
    D_802F1778 = 1;
    view_limits_locked = 1;
    gameplay_hold = 1;
    WINDOW.fade_step = 8;
    WINDOW.fade = 0;
    controller_clone_alloc(0x58, fortress_back_player_to_limit);

    /* Preserve the unchecked numeric resource IDs and their release order. */
    actor->palette = palette_acquire(pickup_resources + 0x104, 0x100, 0) - 0x80;
    actor->base = pickup_resources;
    SELF->stream = pickup_resources + *(u32 *)pickup_resources;
    actor->render &= ~0x10;
    actor->flags &= ~0x10;
    player_set_horizontal_velocity((byte *)actor, 0);
    texture_release((short)SELF->actor->texture_copy);
    SELF->actor->texture_copy = texture_acquire(0xAA, 0xC5);
    wess_stop_tag(1);
    sfx_play_panned(0x1EB, 0, sfx_pan_at_fixed_x(SELF->actor->x));
    animation_play_phase(4);
    wess_play_tagged_event_with_params(0x248, 1, (int)music_track_params);

    /* Transfer control from the original actor to the second form. */
    BOSS->x = SELF->actor->x + 0x18B9;
    BOSS->y = SELF->actor->y - 0x730;
    controller_clone_alloc(0x100, screen_flash_process);
    actor_list_remove(SELF->actor, &active_actors);
    texture_release((short)SELF->actor->texture_copy);
    palette_release(SELF->actor->palette + 0x80);
    BOSS->render |= 0x10;
    BOSS->flags &= ~0x20;
    SELF->actor = BOSS;
    BOSS->kind = 0x1D;
    SELF->health = shinnok_health[0];
    controller_clone_alloc(0x15, fortress_push_player_from_boss);

    sfx_play_panned(0x1EC, 0, sfx_pan_at_fixed_x(BOSS->x));
    fortress_boss_pose->frame = 0x12;
    scene_select_pose_stream(fortress_boss_file, 1);
    scene_play_poses_forward();
    scene_select_pose_stream(fortress_boss_file, 5);
    stream = STREAM;
    if ((actor_faces_player() & 0xFFFF) == 0x4000)
        fortress_boss_pose->frame = 0;
    else {
        BOSS->yaw = 0;
        SET_END_FRAME();
    }
    do {
        if ((short)BOSS->yaw == 0x400)
            frame = encounter_pose_step_forward();
        else
            frame = encounter_pose_step_reverse();
        if ((frame == 10) | (frame == 24))
            PLAY_SOUND(0xBB);
        controller_wait(2);
    } while (((short)BOSS->yaw == 0x400 && before_last(stream, frame)) ||
             (((short)BOSS->yaw == 0) & (frame >= 2)));
    if ((short)BOSS->yaw == 0x400) {
        BOSS->yaw = 0x800;
        BOSS->render ^= 0x10;
    }
    controller_clone_alloc(0x15, fortress_run_exit_gate);
    while (view_limits_locked)
        controller_wait(2);
    fortress_boss_pose->frame = 0;
    scene_select_pose_stream(fortress_boss_file, 0);
    scene_play_poses_forward();
    gameplay_hold = 0;
    D_8009A8E0 = 1;
    field_802F1330 = 0;
    fortress_boss_pose->frame = 0;
    scene_select_pose_stream(fortress_boss_file, 3);
    stream = STREAM;
    do {
        frame = encounter_pose_step_forward();
        if (frame == 20) {
            PLAY_SOUND(0xBA);
            /* Class 0x15 child receives a word sentinel in the actor slot. */
            SELF->actor = (Actor *)1;
            SELF->args[6] = 1;
            controller_clone_alloc(0x15, camera_shake_unit_amplitude);
            SELF->actor = BOSS;
            pad_schedule_pulses(0x19, 0x2D, 0xF, 3, 0, 6, 5, 6);
        }
        if (!hit && (frame == 19 || frame == 20) &&
            fortress_test_boss_hit(field_802F1700) == 0x8000)
            STRIKE(1);
        controller_wait(2);
    } while (before_last(stream, frame));

    fortress_boss_pose->frame = 0;
    scene_select_pose_stream(fortress_boss_file, 4);
    if (BOSS->render & 0x10) {
        target = -0x4BAF0;
        step = -0x6A4;
    } else {
        target = 0x4BAF0;
        step = 0x6A4;
    }
    /* Approach the selected edge. A hit reverses the step for part
     * of animation 6 before the attack resumes. */
    player_actor->draw_priority = 25;
    while ((short)SELF->health > 0 && PLAYER->health && !field_802F177A &&
           ((target < 0 && BOSS->x > target) || (target > 0 && BOSS->x < target))) {
        frame = encounter_pose_step_forward();
        if ((frame == 17) | (frame == 37))
            PLAY_SOUND(0xBB);
        if ((frame == 20) | (frame == 40)) {
            PLAY_SOUND(0xBA);
            SELF->actor = (Actor *)1;
            SELF->args[6] = 1;
            controller_clone_alloc(0x15, camera_shake_unit_amplitude);
            pad_schedule_pulses(0x19, 0x2D, 0xF, 3, 0, 6, 5, 6);
            SELF->actor = BOSS;
        }
        if (frame == 1)
            hit = 0;
        if ((!field_802F177A & (hit != 1)) && ((frame == 38) | (frame == 39) | (frame == 40)) &&
            fortress_test_boss_hit(field_802F1700) == 0x8000)
            STRIKE(1);
        if ((!field_802F177A & (hit != 2)) && ((frame == 18) | (frame == 19) | (frame == 20)) &&
            fortress_test_boss_hit(field_802F1718) == 0x8000)
            STRIKE(2);
        if (field_802F1330) {
            WINDOW.x_mode = 1;
            view_limits_locked = 1;
            gameplay_hold = 1;
            WINDOW.min_x = WINDOW.max_x = BOSS->x;
            WINDOW.fade_step = 0x20;
            WINDOW.fade = 0;
            SELF->health -= shinnok_health[0] / 5 + 1;
            if ((short)SELF->health < 0)
                SELF->health = 0;
            if ((short)SELF->health <= 0)
                break;
            sfx_play_panned(0x1ED, 0, sfx_pan_at_fixed_x(BOSS->x));
            field_802F1330 = 0;
            scene_select_pose_stream(fortress_boss_file, 6);
            fortress_boss_pose->frame = 0;
            stream = STREAM;
            do {
                frame = encounter_pose_step_forward();
                if ((frame == 10) | (frame == 17))
                    PLAY_SOUND(0xBB);
                if (frame < 17)
                    BOSS->x -= step;
                controller_wait(2);
            } while (before_last(stream, frame));
            view_limits_locked = 0;
            WINDOW.x_mode = 0;
            WINDOW.fade = 0;
            gameplay_hold = 0;
            fortress_boss_pose->frame = 0;
            scene_select_pose_stream(fortress_boss_file, 3);
            stream = STREAM;
            do {
                frame = encounter_pose_step_forward();
                if ((!field_802F177A & !hit) && (frame == 19 || frame == 20) &&
                    fortress_test_boss_hit(field_802F1700) == 0x8000)
                    STRIKE(1);
                controller_wait(2);
            } while (before_last(stream, frame));
            fortress_boss_pose->frame = 0;
            scene_select_pose_stream(fortress_boss_file, 4);
        } else {
            BOSS->x += step;
            controller_wait(2);
        }
    }

    /* End the approach and choose the closing animation. */
    scene_select_pose_stream(fortress_boss_file, 3);
    SET_END_FRAME();
    scene_play_poses_backward();
    WINDOW.x_mode = 1;
    view_limits_locked = 1;
    WINDOW.min_x = WINDOW.max_x = BOSS->x;
    WINDOW.fade_step = 8;
    WINDOW.fade = 0;
    if (!field_802F177A || !PLAYER->health) {
        if (!PLAYER->health)
            scene_select_pose_stream(fortress_boss_file, 5);
        else {
            scene_select_pose_stream(fortress_boss_file, 7);
            wess_stop_tag(1);
            wess_play_tagged_event_with_params(0x249, 1, (int)music_track_params);
            sfx_play_panned(0x1ED, 0, sfx_pan_at_fixed_x(BOSS->x));
        }
        stream = STREAM;
        if (BOSS->render & 0x10)
            fortress_boss_pose->frame = 0;
        else {
            BOSS->yaw = 0x400;
            SET_END_FRAME();
        }
        do {
            if ((short)BOSS->yaw != 0x400)
                frame = encounter_pose_step_forward();
            else
                frame = encounter_pose_step_reverse();
            if (frame == 10 || (frame == 24 && PLAYER->health) ||
                (frame == 28 && !PLAYER->health))
                PLAY_SOUND(0xBB);
            controller_wait(2);
        } while (((short)BOSS->yaw != 0x400 && before_last(stream, frame)) ||
                 (((short)BOSS->yaw == 0x400) & (frame >= 2)));
        if ((short)BOSS->yaw != 0x400)
            BOSS->yaw = 0x400;
    }
    if ((short)SELF->health <= 0) {
        boss_controller = 0;
        BOSS->yaw = 0;
        sfx_play_panned(0x22E, 0, sfx_pan_at_fixed_x(BOSS->x));
        fortress_boss_pose->frame = 0;
        scene_select_pose_stream(fortress_boss_file, 8);
        scene_play_poses_forward();
        view_limits_locked = 0;
        gameplay_hold = 0;
        BOSS->z = -1;
        WINDOW.x_mode = 0;
        WINDOW.fade = 0;
        wess_stop_tag(1);
        wess_play_tagged_event_with_params(0x24A, 1, (int)music_track_params);
        while (!field_802F177A)
            controller_wait(2);
        controller_wait(60);
        field_80111C6C = 1;
        SELF->arg0 = 1;
        controller_clone_alloc(0x15, transition_to_mapped_stage);
        controller_exit_current();
    }
    sfx_play_panned(0x1EC, 0, sfx_pan_at_fixed_x(BOSS->x));
    fortress_boss_pose->frame = 0;
    scene_select_pose_stream(fortress_boss_file, 1);
    scene_play_poses_forward();
    SELF->arg0 = 1;
    if (!PLAYER->health)
        controller_clone_alloc(0x15, continue_panel_run);
    else
        controller_clone_alloc(0x15, transition_to_mapped_stage);
    for (;;)
        scene_play_poses_forward();
}
