#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"
extern byte field_800A132A;
extern int bridge_boss_file;
extern EncounterRegion bridge_802F2138;
extern void scene_select_pose_stream(int, int), reaction_uppercut_launch(void);
void bridge_boss_uppercut(void)
{
    u16 damage;
    int triggered = 0, frame;
    u32 *stream, word;
    damage = 16;
    scene_select_pose_stream(bridge_boss_file, 5);
    stream = (u32 *)g_current_controller->stream;
    bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 5)) && frame < 9 &&
            bridge_test_pose_region(&bridge_802F2138, 0) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            field_800A132A = 1;
            triggered = 1;
            actor_install_reaction((int)reaction_uppercut_launch, g_player_controller);
        }
        controller_wait(2);
        /* The stream stores this limit in little-endian order. */
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}
