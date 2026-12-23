#include "action_calls.h"
#include "earth_regions.h"
#include "earth_anchor.h"
#include "stage_sound.h"
#include "restart.h"

extern Controller *earth_boss;
extern byte *earth_boss_file;
extern short D_800C114E;
extern short D_800C25A2;
extern byte field_802C1193[];
extern int actor_faces_player(void);
extern int overlay_target_802EF288(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(byte *, int);
extern void camera_shake_unit_amplitude(void);
extern void scene_play_poses_forward(void);
extern void earth_boss_guard_above(void);
extern void earth_boss_ground_slam(void);
extern void earth_boss_run(void);
extern void earth_boss_step_dust(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SCALED(word) ((u32)((int)((u32)(word) * 0xE0) >> 8) << 8)
#define SWAP32(x) (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))
#define MIRRORED() (encounter_actor->render & 0x10)
#define REACT() (ABS(delta) < 0x168F8 && g_player_controller->airborne_ticks && \
    (((int)player_actor->velocity_x > 0 && MIRRORED()) || \
     ((int)player_actor->velocity_x < 0 && !MIRRORED())) && \
    random_permille((1000 - (short)earth_boss->health * 10) * 3 / 10) == 0x8000)

void earth_boss_approach(void)
{
    int distance, delta, step, frame;
    register int approach __asm__("$2");
    register int previous __asm__("$16");
    u32 *stream, word;

    /* 80068174 compares the incoming s0 before the first step. */
    __asm__("" : "=r"(previous));
    frame = previous;
    step = earth_boss->arg0;
    delta = player_actor->x - encounter_actor->x;
    if (REACT()) {
        earth_boss_guard_above();
        return;
    }
    approach = ABS(delta) > 0xF0A5;
    if (approach) {
        if (g_current_controller->action != 0x305) {
            scene_select_pose_stream(earth_boss_file, 1);
            earth_boss_pose->frame = 0;
            scene_play_poses_forward();
        }
        g_current_controller->action = 0x305;
        earth_boss_pose->frame = 0;
        scene_select_pose_stream(earth_boss_file, 2);
        ANCHOR_DISTANCE(distance, start);
        while (!overlay_target_802EF288() &&
               (distance > 0x4650 ||
                ((g_player_controller->action != 0x210) & (g_player_controller->action != 0x215))) &&
               (int)earth_boss->args[1] < D_800C25A2 &&
               (ABS(player_actor->x - encounter_actor->x) > 0xF0A5 || ((frame != 24) & (frame != 60))) &&
               (actor_faces_player() & 0xFFFF) == 0x8000 &&
               (encounter_actor->x > 0x1B1259 || !MIRRORED())) {
            ANCHOR_DISTANCE(distance, step);
            if (frame == 60)
                earth_boss->args[1]++;
            frame = encounter_pose_step_forward();
            if ((frame == 24) | (frame == 55)) {
                g_current_controller->actor = (Actor *)1;
                g_current_controller->args[6] = 1;
                controller_clone_alloc(0x15, camera_shake_unit_amplitude);
                D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15;
                D_802C1188.trigger.control15 = 1;
                sfx_play_tagged(0xBB, 0, sfx_pan_at_fixed_x(encounter_actor->x), &D_802C1188.trigger);
                if (frame == 24)
                    g_current_controller->args[6] = 6;
                else
                    g_current_controller->args[6] = 11;
                controller_clone_alloc(0x15, earth_boss_step_dust);
                g_current_controller->actor = encounter_actor;
            }
            if ((u32)(frame - 25) >= 6 && (u32)(frame - 55) >= 6) {
                if (ABS(((encounter_actor->x + step) >> 8) - scene_objects[D_800C114E].x) < 166 &&
                    scene_objects[D_800C114E].y >
                    ((int)(SCALED(earth_boss_pose[1].y) + encounter_actor->y) >> 8) - 20) {
                    if (random_permille(500) == 0x8000) {
                        earth_boss_ground_slam();
                        RESUME(earth_boss_run);
                        return;
                    }
                    earth_boss_pose->frame = 0;
                    g_current_controller->action = 0x303;
                    scene_select_pose_stream(earth_boss_file, 0);
                    return;
                }
                encounter_actor->x += step;
            }
            if (REACT()) {
                earth_boss_guard_above();
                RESUME(earth_boss_run);
                return;
            }
            controller_wait(2);
        }
        if (distance < 0x4650 &&
            ((g_player_controller->action == 0x210) | (g_player_controller->action == 0x215)))
            return;
        if (frame == 24) {
            scene_select_pose_stream(earth_boss_file, 19);
            earth_boss_pose->frame = 0;
            stream = (u32 *)g_current_controller->stream;
            do {
                frame = encounter_pose_step_forward();
                encounter_actor->x += step;
                controller_wait(2);
                word = stream[1];
            } while (frame < (int)SWAP32(word) - 1);
            earth_boss_pose->frame = 0;
            g_current_controller->action = 0x303;
            scene_select_pose_stream(earth_boss_file, 0);
            g_current_controller->actor = (Actor *)1;
            g_current_controller->args[6] = 1;
            controller_clone_alloc(0x15, camera_shake_unit_amplitude);
            D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15;
            field_802C1193[0] = 1;
            sfx_play_tagged(0xBB, 0, sfx_pan_at_fixed_x(encounter_actor->x), &D_802C1188.trigger);
            g_current_controller->args[6] = 11;
            controller_clone_alloc(0x15, earth_boss_step_dust);
            g_current_controller->actor = encounter_actor;
        }
    }
}
