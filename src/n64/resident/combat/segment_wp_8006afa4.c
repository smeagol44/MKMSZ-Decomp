#include "action_calls.h"
#include "restart.h"
#include "encounter_pose.h"
extern Controller *earth_boss;
extern short field_802C184C;
extern int earth_boss_file;
extern Actor *encounter_actor;
extern u16 health_by_kind[];
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int), scene_play_poses_forward(void), earth_boss_apply_damage(int), earth_boss_mirror(void);
extern EncounterPose *earth_boss_pose;
extern void earth_boss_run(void);
/* A lethal transfer can leave before the 0x503 state is installed. */
void earth_boss_lift_reaction(void)
{
    if ((short)health_by_kind[encounter_actor->kind] >> 2 < (short)earth_boss->health)
        field_802C184C = 0;
    if ((u16)actor_faces_player() == 0x4000) earth_boss_mirror();
    earth_boss_apply_damage(20);
    earth_boss->action = 0x503;
    gameplay_sfx_wrapper(0x14, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    gameplay_sfx_wrapper(0xAE, 6, sfx_pan_at_fixed_x(encounter_actor->x));
    scene_select_pose_stream(earth_boss_file, 0x12);
    earth_boss_pose->frame = 0;
    scene_play_poses_forward();
    RESUME_WITH_TARGET(earth_boss_run);
}
