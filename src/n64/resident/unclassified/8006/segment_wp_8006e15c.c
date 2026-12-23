#include "action_calls.h"
#include "encounter_pose.h"
extern Actor *encounter_actor;
extern int prison_bridge_boss_file;
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int);
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))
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
