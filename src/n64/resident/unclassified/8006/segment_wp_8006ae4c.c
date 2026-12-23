#include "action_calls.h"
#include "restart.h"
extern Controller *earth_boss;
extern short field_802C184C;
extern int earth_boss_file;
extern Actor *encounter_actor;
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int), scene_play_poses_forward(void), earth_boss_apply_damage(int);
typedef struct {
    byte pad[0x44];
    int frame_index;
} Record44;
extern Record44 *earth_boss_pose;
extern void earth_boss_run(void);

void earth_boss_light_hit(void)
{
    int sfx, sfx2;
    field_802C184C = 0;
    earth_boss_apply_damage(2);
    earth_boss->action = 0x503;
    if (random_permille(500) == 0x8000) sfx = 3; else sfx = 4;
    sfx2 = 0xB0;
    gameplay_sfx_wrapper(sfx, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    if (random_permille(500) == 0x8000) sfx2 = 0xAF;
    gameplay_sfx_wrapper(sfx2, 6, sfx_pan_at_fixed_x(encounter_actor->x));
    scene_select_pose_stream(earth_boss_file, 15);
    earth_boss_pose->frame_index = 0;
    scene_play_poses_forward();
    RESUME_WITH_TARGET(earth_boss_run);
}
