#include "action_calls.h"
#include "restart.h"

extern Controller *prison_bridge_boss;
extern Actor *encounter_actor;
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int);
extern void prison_bridge_boss_apply_damage(int);
extern void scene_play_poses_forward(void);
extern void prison_bridge_boss_mirror(void);
extern void prison_bridge_boss_run(void);
extern int prison_bridge_boss_file;
extern int game_clock;
extern int __osEepromTimer;
typedef struct {
    byte pad[0x44];
    int frame_index;
} Record44;
extern Record44 *prison_bridge_boss_pose;

void prison_bridge_boss_medium_hit(void)
{
    int sound;
    __osEepromTimer = game_clock;
    if ((u16)actor_faces_player() == 0x4000) prison_bridge_boss_mirror();
    prison_bridge_boss_apply_damage(2);
    prison_bridge_boss->action = 0x503;
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 3 : 4, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    sound = (-(random_permille(500) != 0x8000) & 0x20F) | 0x20E;
    gameplay_sfx_wrapper(sound, 0, sfx_pan_at_fixed_x(encounter_actor->x));
    scene_select_pose_stream(prison_bridge_boss_file, 5);
    prison_bridge_boss_pose->frame_index = 0;
    scene_play_poses_forward();
    RESUME(prison_bridge_boss_run);
}
