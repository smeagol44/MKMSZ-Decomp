#include "action_calls.h"
#include "encounter_pose.h"
extern int earth_boss_file;
extern void scene_select_pose_stream(int, int);
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))

void earth_boss_guard_above(void)
{
    int done, count, frame;
    u32 *stream;
    frame = 0;
    g_current_controller->action = 0x700;
    scene_select_pose_stream(earth_boss_file, 5);
    done = 0;
    count = 0;
    stream = (u32 *)g_current_controller->stream;
    earth_boss_pose->frame = 0;
    do {
        if (!done) {
            if (frame < 5)
                frame = encounter_pose_step_forward();
            else
                count++;
        } else
            frame = encounter_pose_step_reverse();
        if (count >= 31 || !g_player_controller->airborne_ticks)
            done = 1;
        if (done && g_player_controller->airborne_ticks) {
            done = 0;
            count = 0;
        }
        controller_wait(2);
    } while ((!done && frame < (int)SWAP32(stream[1]) - 1) || (done && frame >= 2));
}
