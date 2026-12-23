#include "action_calls.h"
#include "restart.h"
typedef struct {
    byte pad[0x44];
    int frame_index;
} BridgeView;
extern BridgeView *field_801AE460;
extern Actor *D_802C19C8;
extern byte D_802F220C;
extern int bridge_802F2214;
extern Controller *bridge_802F2228;
extern int actor_faces_player(void), sfx_pan_at_fixed_x(int);
extern void bridge_boss_mirror(void), bridge_boss_apply_damage(int), bridge_boss_turn(void);
extern void scene_select_pose_stream(int, int), scene_play_poses_forward(void);

void bridge_boss_light_hit(void)
{
    int a, b;
    bridge_802F2228->action = 0x503;
    if ((u16)actor_faces_player() == 0x4000)
        bridge_boss_mirror();
    bridge_boss_apply_damage(1);
    a = random_permille(500) == 0x8000 ? 3 : 4;
    b = 0x21E;
    gameplay_sfx_wrapper(a, 0, (signed char)sfx_pan_at_fixed_x(D_802C19C8->x));
    if (random_permille(500) == 0x8000)
        b = 0x21D;
    gameplay_sfx_wrapper(b, 0, (signed char)sfx_pan_at_fixed_x(D_802C19C8->x));
    scene_select_pose_stream(bridge_802F2214, 4);
    field_801AE460->frame_index = 0;
    scene_play_poses_forward();
    D_802F220C = 1;
    RESUME(bridge_boss_turn);
}
