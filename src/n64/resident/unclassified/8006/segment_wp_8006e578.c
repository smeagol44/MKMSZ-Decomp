#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"
extern Actor *encounter_actor;
extern int prison_bridge_boss_file;
extern EncounterRegion D_800A4D68[];
extern void D_8004F468(void);
extern void scene_select_pose_stream(int, int);
void prison_bridge_boss_side_strike(void)
{
    u16 damage;
    int triggered = 0, frame;
    u32 *stream, word;
    damage = 16;
    scene_select_pose_stream(prison_bridge_boss_file, 13);
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 11)) && frame < 14 &&
            encounter_test_pose_region(D_800A4D68, 0) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            triggered = 1;
            g_player_controller->args[6] = encounter_actor->x;
            g_player_controller->args[7] = 0;
            g_player_controller->saved_entry = D_8004F468;
            actor_install_reaction((int)D_8004F468, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}
