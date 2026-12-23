#include "stage_sound.h"
#include "actors.h"
#include "encounter_pose.h"
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int x);
extern void controller_clone_alloc(int a, void *b);
extern void controller_wait(int ticks);
extern int earth_boss_active;
extern Actor *encounter_actor;
extern byte D_80037C80[];
extern byte D_8006BCD0[];

/* Recheck facing after each wait. Switching from frame 1 to reverse
 * selects the stream limit, including the next stream's initial bytes
 * in the last part on the three tested routes. See omega13-collision. */
int encounter_play_turn(void)
{
    int reverse = 0;
    int frame;
    u32 *stream = (u32 *)g_current_controller->stream;
    u32 word;

    do {
        if ((!reverse && (actor_faces_player() & 0xFFFF) == 0x8000) ||
            (reverse && (actor_faces_player() & 0xFFFF) == 0x4000))
            reverse ^= 1;
        if (!reverse)
            frame = encounter_pose_step_forward();
        else
            frame = encounter_pose_step_reverse();
        if (earth_boss_active != 0 && ((frame == 14 | frame == 32) || frame == 0x35)) {
            g_current_controller->actor = (Actor *)1;
            g_current_controller->args[6] = 1;
            controller_clone_alloc(0x15, D_80037C80);
            D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15;
            D_802C1188.trigger.control15 = 1;
            sfx_play_tagged(0xBB, 0, sfx_pan_at_fixed_x(encounter_actor->x), &D_802C1188);
            if (frame == 32)
                g_current_controller->args[6] = 6;
            else
                g_current_controller->args[6] = 11;
            controller_clone_alloc(0x15, D_8006BCD0);
            g_current_controller->actor = encounter_actor;
        }
        controller_wait(2);
    } while ((!reverse && frame < (int)(((stream[1] >> 24) | (((int)stream[1] >> 8) & 0xff00) |
                           ((stream[1] << 8) & 0xff0000) | ((stream[1] << 24) & 0xff000000)) - 1)) ||
             ((reverse != 0) & (frame >= 2)));
    return reverse;
}
