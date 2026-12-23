#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"
extern Actor *bridge_boss_actor;
extern int bridge_boss_file;
extern EncounterRegion bridge_802F2138;
extern void reaction_hazard_high_launch(void);
extern int sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int);
void bridge_boss_shove(void)
{
    u16 damage;
    int triggered = 0, frame;
    u32 *stream, word;
    damage = 16;
    gameplay_sfx_wrapper(0x227, 0, (signed char)sfx_pan_at_fixed_x(bridge_boss_actor->x));
    scene_select_pose_stream(bridge_boss_file, 6);
    stream = (u32 *)g_current_controller->stream;
    bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 5)) && frame < 9 &&
            bridge_test_pose_region(&bridge_802F2138, 0) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            triggered = 1;
            g_player_controller->args[6] = bridge_boss_actor->x;
            g_player_controller->saved_entry = reaction_hazard_high_launch;
            actor_install_reaction((int)reaction_hazard_high_launch, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}
