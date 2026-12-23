#include "action_calls.h"
#include "restart.h"
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int), prison_bridge_boss_apply_damage(int), scene_play_poses_forward(void);
extern void prison_bridge_boss_mirror(void), earth_boss_turn(void);
extern int field_802C1AB8, field_802C0CE8, D_800BF280;
typedef struct {
    byte pad[0x44];
    int frame_index;
} Record44;
extern Record44 *field_802ECD70;

void prison_bridge_boss_medium_hit(void)
{
    int sound;
    D_800BF280 = field_802C0CE8;
    if ((u16)actor_faces_player() == 0x4000) prison_bridge_boss_mirror();
    prison_bridge_boss_apply_damage(2);
    field_800C11DC->action = 0x503;
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 3 : 4, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    sound = (-(random_permille(500) != 0x8000) & 0x20F) | 0x20E;
    gameplay_sfx_wrapper(sound, 0, sfx_pan_at_fixed_x(field_802C1900->x));
    scene_select_pose_stream(field_802C1AB8, 5);
    field_802ECD70->frame_index = 0;
    scene_play_poses_forward();
    RESUME(earth_boss_turn);
}
