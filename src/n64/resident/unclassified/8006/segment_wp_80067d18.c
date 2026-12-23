#include "actors.h"
typedef struct {
    byte pad[0x44];
    int frame_index;
} BridgeView;
extern BridgeView *field_8010BCA0;
extern int field_802E829C;
extern int actor_faces_player(void);
extern void scene_select_pose_stream(int, int), scene_play_poses_backward(void);

void earth_boss_stand(void)
{
    Controller *c;
    if (g_current_controller->action == 0x305 && (u16)actor_faces_player() == 0x8000) {
        int x, v;
        scene_select_pose_stream(field_802E829C, 1);
        x = ((int *)g_current_controller->stream)[1];
        v = ((u32)x >> 24) | ((x >> 8) & 0xFF00) | ((x << 8) & 0xFF0000) | (x << 24);
        field_8010BCA0->frame_index = v;
        scene_play_poses_backward();
    }
    c = g_current_controller;
    if (c->action != 0x303) {
        field_8010BCA0->frame_index = 0;
        c->action = 0x303;
        scene_select_pose_stream(field_802E829C, 0);
    }
}
