#include "action_calls.h"
#include "encounter_pose.h"
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))

void scene_play_poses_forward(void)
{
    int frame;
    u32 *stream = (u32 *)g_current_controller->stream;
    do {
        frame = encounter_pose_step_forward();
        controller_wait(2);
    } while (frame < (int)SWAP32(stream[1]) - 1);
}
