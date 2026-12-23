#include "actors.h"
#include "encounter_pose.h"
extern int bridge_boss_file;
extern int actor_faces_player(void);
extern void scene_select_pose_stream(int, int), scene_play_poses_backward(void), controller_wait(int);

void bridge_boss_stand(void)
{
    Controller *c;
    if (g_current_controller->action == 0x305 && (u16)actor_faces_player() == 0x8000) {
        scene_select_pose_stream(bridge_boss_file, 1);
        bridge_boss_pose->frame = 6;
        scene_play_poses_backward();
    }
    c = g_current_controller;
    if (c->action != 0x303) {
        bridge_boss_pose->frame = 0;
        c->action = 0x303;
        scene_select_pose_stream(bridge_boss_file, 0);
        return;
    }
    encounter_pose_step_forward();
    controller_wait(2);
}
