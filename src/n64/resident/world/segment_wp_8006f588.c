#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern int field_802C1AB8;
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int), prison_bridge_boss_stand(void), prison_bridge_boss_approach(void), prison_bridge_boss_decide(void);
extern void prison_bridge_boss_mirror(void);
void earth_boss_turn(void)
{
    prison_bridge_boss_stand();
    if ((u16)actor_faces_player() == 0x4000) {
        g_current_controller->action = 0x300;
        scene_select_pose_stream(field_802C1AB8, 3);
        gameplay_sfx_wrapper(0x209, 0, sfx_pan_at_fixed_x(field_802C1900->x));
        field_802ECD70->frame = 0;
        if (!encounter_play_turn()) prison_bridge_boss_mirror();
        RESUME_WITH_TARGET(earth_boss_turn);
    }
    while (field_800C11DC->args[0] || g_player_controller->action == 0x502) {
        encounter_pose_step_forward();
        field_800C11DC->args[0]--;
        controller_wait(4);
    }
    prison_bridge_boss_approach();
    prison_bridge_boss_decide();
    RESUME_WITH_TARGET(earth_boss_turn);
}
