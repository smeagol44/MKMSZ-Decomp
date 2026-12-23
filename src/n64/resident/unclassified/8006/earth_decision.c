#include "action_calls.h"
#include "earth_anchor.h"

extern short D_800C25A2;
extern Controller *field_800C11CC;
extern byte *field_802E829C;
extern int actor_faces_player(void);
extern void scene_play_poses_backward(void);
extern void scene_select_pose_stream(byte *base, int index);
extern void earth_boss_ground_slam(void);
extern void earth_boss_heavy_strike(void);
extern void earth_boss_low_strike(void);
extern void earth_boss_quick_strike(void);
extern void earth_boss_long_strike(void);
extern void earth_boss_grab(void);
extern int overlay_target_802EF288(void);

#define ACTION_210_OR_215() ((g_player_controller->action == 0x210) | (g_player_controller->action == 0x215))

static __inline__ int swap_word(u32 u)
{
    return (u >> 24) | (((int)u >> 8) & 0xFF00) | ((u << 8) & 0xFF0000) | (u << 24);
}

void earth_boss_decide(void)
{
    int distance, react;

    if (g_player_controller->action == 0x502)
        return;

    ANCHOR_DISTANCE(distance, decision);
    if (distance < 0x4650 && ACTION_210_OR_215()) {
        g_current_controller->action = 0x100;
        earth_boss_low_strike();
        return;
    }
    if (g_current_controller->action == 0x305 && (actor_faces_player() & 0xFFFF) == 0x8000) {
        scene_select_pose_stream(field_802E829C, 1);
        field_8010BCA0->frame = swap_word(((u32 *)g_current_controller->stream)[1]);
        scene_play_poses_backward();
    }
    g_current_controller->action = 0x100;
    react = 0;
    if (((g_player_controller->action == 0x302) | (g_player_controller->action == 0x106)) ||
        g_player_controller->action == 0x107 || g_player_controller->action == 0x108 || ACTION_210_OR_215())
        react = 1;
    if (overlay_target_802EF288() || (int)field_800C11CC->args[1] >= D_800C25A2) {
        earth_boss_ground_slam();
        field_800C11CC->args[1] = 0;
        return;
    }
    field_800C11CC->args[1] = 0;
    if (distance < 0x4650 || ACTION_210_OR_215()) {
        if (react)
            earth_boss_low_strike();
        else if (random_permille(750) == 0x8000)
            earth_boss_quick_strike();
        else
            earth_boss_heavy_strike();
    } else if (react || random_permille(500) == 0x8000) {
        earth_boss_heavy_strike();
    } else if (random_permille(250) == 0x8000 || distance < 0x7148) {
        earth_boss_long_strike();
    } else if (random_permille(750) == 0x8000) {
        earth_boss_grab();
    } else {
        earth_boss_ground_slam();
    }
}
