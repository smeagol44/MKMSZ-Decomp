#include "action_calls.h"
#include "restart.h"
#include "encounter_pose.h"
extern Controller *field_800C11CC;
extern short field_802C184C;
extern int field_802E829C;
extern Actor *field_802C1900;
extern u16 field_800A5F54[];
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int), scene_play_poses_forward(void), earth_boss_apply_damage(int), earth_boss_mirror(void);
extern EncounterPose *field_8010BCA0;
extern void earth_boss_run(void);
/* A lethal transfer can leave before the 0x503 state is installed. */
void earth_boss_lift_reaction(void)
{
    if ((short)field_800A5F54[field_802C1900->kind] >> 2 < (short)field_800C11CC->health)
        field_802C184C = 0;
    if ((u16)actor_faces_player() == 0x4000) earth_boss_mirror();
    earth_boss_apply_damage(20);
    field_800C11CC->action = 0x503;
    gameplay_sfx_wrapper(0x14, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    gameplay_sfx_wrapper(0xAE, 6, sfx_pan_at_fixed_x(field_802C1900->x));
    scene_select_pose_stream(field_802E829C, 0x12);
    field_8010BCA0->frame = 0;
    scene_play_poses_forward();
    RESUME_WITH_TARGET(earth_boss_run);
}
