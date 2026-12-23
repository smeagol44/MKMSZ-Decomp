#include "action_calls.h"
#include "encounter_pose.h"

extern int bridge_802F2214;
extern Controller *bridge_802F2228;
extern int field_800BF358;
extern int field_802C1928;
extern Actor *field_802C19C8;
extern int actor_faces_player(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_fixed_x(int x);
extern void scene_play_poses_forward(void);
extern void scene_select_pose_stream(byte *base, int index);

#define DELTA(a, b) ((int)((u32)(a) - (b)))
#define DIST(a, b) (DELTA(a, b) >= 0 ? DELTA(a, b) : DELTA(b, a))
#define GAP DIST(player_actor->x, field_802C19C8->x)
#define NEXT_X ((int)((u32)field_802C19C8->x + step))

void bridge_boss_approach(void)
{
    int distance, step, frame;
    step = bridge_802F2228->arg0;
    distance = GAP;
    if (distance > 0x1839C || bridge_802F2228->args[2]) {
        bridge_802F2228->args[2] = 0;
        scene_select_pose_stream((byte *)bridge_802F2214, 3);
        field_801AE460->frame = 0;
        scene_play_poses_forward();
        scene_select_pose_stream((byte *)bridge_802F2214, 1);
        field_801AE460->frame = 0;
        g_current_controller->action = 0x305;
        /* Keep the saved distance for the action test, then check the live positions. */
        while ((distance > 0x9D24 || g_player_controller->action != 0x210) &&
               GAP > 0x9D24 && (u16)actor_faces_player() == 0x8000) {
            frame = encounter_pose_step_forward();
            if (frame == 8 || frame == 23)
                sfx_play_panned(0x221, 0, sfx_pan_at_fixed_x(field_802C19C8->x));
            if (step < 0 && NEXT_X < field_800BF358) {
                field_802C19C8->x = field_800BF358;
                break;
            }
            if (step > 0 && NEXT_X > field_802C1928) {
                field_802C19C8->x = field_802C1928;
                break;
            }
            field_802C19C8->x = NEXT_X;
            controller_wait(2);
            distance = GAP;
        }
    }
}
