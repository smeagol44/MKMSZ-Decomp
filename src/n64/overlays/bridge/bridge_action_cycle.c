#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"

extern byte D_802F220C;
extern int bridge_802F2214;
extern Controller *bridge_802F2228;

extern int actor_faces_player(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void scene_select_pose_stream(byte *base, int index);
extern void bridge_boss_stand(void);
extern void bridge_boss_approach(void);
extern void bridge_boss_mirror(void);
extern void bridge_boss_choose_attack(void);

void bridge_boss_turn(void)
{
    bridge_802F2228->args[2] = 0;
    if (D_802F220C != 0) {
        bridge_boss_choose_attack();
    }
    bridge_boss_stand();
    if ((u16)actor_faces_player() == 0x4000) {
        g_current_controller->action = 0x300;
        scene_select_pose_stream((byte *)bridge_802F2214, 0xA);
        field_801AE460->frame = 0;
        if (encounter_play_turn() == 0) {
            bridge_boss_mirror();
        }
        sfx_play_panned(0x220, 0, 0x40);
        RESUME_WITH_TARGET(bridge_boss_turn);
    }
    /* Action 0x502 keeps the loop running even when decrement wraps. */
    while (bridge_802F2228->args[0] || g_player_controller->action == 0x502) {
        encounter_pose_step_forward();
        bridge_802F2228->args[0] -= 1;
        if (D_802F220C != 0) {
            bridge_802F2228->args[0] = 0;
            break;
        }
        controller_wait(2);
    }
    bridge_boss_approach();
    bridge_boss_choose_attack();
    RESUME_WITH_TARGET(bridge_boss_turn);
}
