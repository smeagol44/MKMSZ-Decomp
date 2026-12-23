#include "action_calls.h"
#include "encounter_pose.h"
#include "earth_regions.h"
#include "restart.h"

extern short D_800C114E, field_802C184C;
extern Controller *field_800C11CC;
extern Actor *field_802C1900;
extern byte *field_802E829C;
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
        sfx_play_panned(sound, 0, sfx_pan_at_fixed_x(field_802C1900->x));
        earth_boss_guard_above();
    } else {
        field_802C184C++;
        if ((actor_faces_player() & 0xFFFF) == 0x4000)
            earth_boss_mirror();
        earth_boss_apply_damage(5);
        field_800C11CC->action = 0x503;
        if (field_800C11CC->arg0 > 0)
            step = -0x6AA;
        sfx_play_panned(0x14, 0, sfx_pan_at_fixed_x(field_802C1900->x));
        sfx_play_panned(0xAE, 6, sfx_pan_at_fixed_x(field_802C1900->x));
        scene_select_pose_stream(field_802E829C, 17);
        field_8010BCA0->frame = 0;
        stream = (u32 *)g_current_controller->stream;
        do {
            frame = encounter_pose_step_forward();
            if ((frame == 15) | (frame == 35)) {
                g_current_controller->actor = (Actor *)1;
                g_current_controller->args[6] = 1;
                controller_clone_alloc(0x15, camera_shake_unit_amplitude);
                sfx_play_panned(0xBB, 0, sfx_pan_at_fixed_x(field_802C1900->x));
                if (frame == 35)
                    g_current_controller->args[6] = 6;
                else
                    g_current_controller->args[6] = 11;
                controller_clone_alloc(0x15, earth_boss_step_dust);
                g_current_controller->actor = field_802C1900;
            }
            if (frame >= 5 &&
                (ABS(((field_802C1900->x + step) >> 8) - scene_objects[D_800C114E].x) > 0xA6 ||
                 scene_objects[D_800C114E].y <
                    ((int)(SCALED(field_8010BCA0[1].y) + field_802C1900->y) >> 8) - 20)) {
                int x = field_802C1900->x + step;
                if ((u32)x - 0x1B125B <= 0x83CA4)
                    field_802C1900->x = x;
            }
            controller_wait(2);
            word = stream[1];
        } while (frame < (int)(SWAP32(word) - 1));
    }
    RESUME_WITH_TARGET(earth_boss_run);
}
