#include "action_calls.h"
#include "encounter_pose.h"

extern int bridge_boss_file;
extern Controller *bridge_boss;
extern int boss_min_x;
extern int boss_max_x;
extern Actor *bridge_boss_actor;
extern int actor_faces_player(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_play_poses_forward(void);
extern void scene_select_pose_stream(byte *base, int index);

#define DELTA(a, b) ((int)((u32)(a) - (b)))
#define DIST(a, b) (DELTA(a, b) >= 0 ? DELTA(a, b) : DELTA(b, a))
#define GAP DIST(player_actor->x, bridge_boss_actor->x)
#define NEXT_X ((int)((u32)bridge_boss_actor->x + step))

void bridge_boss_approach(void)
{
    int distance, step, frame;
    step = bridge_boss->arg0;
    distance = GAP;
    if (distance > 0x1839C || bridge_boss->args[2]) {
        bridge_boss->args[2] = 0;
        scene_select_pose_stream((byte *)bridge_boss_file, 3);
        bridge_boss_pose->frame = 0;
        scene_play_poses_forward();
        scene_select_pose_stream((byte *)bridge_boss_file, 1);
        bridge_boss_pose->frame = 0;
        g_current_controller->action = 0x305;
        /* Keep the saved distance for the action test, then check the live positions. */
        while ((distance > 0x9D24 || g_player_controller->action != 0x210) &&
               GAP > 0x9D24 && (u16)actor_faces_player() == 0x8000) {
            frame = encounter_pose_step_forward();
            if (frame == 8 || frame == 23)
                sfx_play_panned(0x221, 0, sfx_pan_at_fixed_x(bridge_boss_actor->x));
            if (step < 0 && NEXT_X < boss_min_x) {
                bridge_boss_actor->x = boss_min_x;
                break;
            }
            if (step > 0 && NEXT_X > boss_max_x) {
                bridge_boss_actor->x = boss_max_x;
                break;
            }
            bridge_boss_actor->x = NEXT_X;
            controller_wait(2);
            distance = GAP;
        }
    }
}
