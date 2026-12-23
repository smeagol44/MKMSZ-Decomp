#include "action_calls.h"
#include "encounter_pose.h"
#include "earth_regions.h"
#include "restart.h"

extern short D_800C114E, field_802C184C;
extern Controller *earth_boss;
extern Actor *encounter_actor;
extern byte *earth_boss_file;
extern int actor_faces_player(void);
extern void camera_shake_unit_amplitude(void);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(byte *, int);
extern void earth_boss_guard_above(void), earth_boss_mirror(void), earth_boss_run(void);
extern void earth_boss_apply_damage(int), earth_boss_step_dust(void);

#define SWAP32(x) (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | ((x) << 24))
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SCALED(word) ((u32)((int)((u32)(word) * 0xE0) >> 8) << 8)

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
