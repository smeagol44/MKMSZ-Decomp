#include "action_calls.h"
#include "encounter_pose.h"
extern byte *prison_bridge_boss_file;
extern int actor_faces_player(void);
extern void scene_play_poses_backward(void);
extern void controller_wait(int);
extern void scene_select_pose_stream(byte *, int);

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
