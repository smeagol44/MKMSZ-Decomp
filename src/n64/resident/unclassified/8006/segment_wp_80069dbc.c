#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"
extern Actor *encounter_actor;
extern Controller *earth_boss;
extern int earth_boss_file;
extern int game_clock;
extern short D_80111FF4;
extern EncounterRegion D_800A4C80;
extern void reaction_hazard_high_launch(void);
extern int sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int);
void earth_boss_heavy_strike(void)
{
    u16 damage;
    int triggered = 0, frame, x;
    u32 *stream, word;
    damage = 0x21;
    D_80111FF4 = game_clock;
    scene_select_pose_stream(earth_boss_file, 5);
    stream = (u32 *)g_current_controller->stream;
    if (g_current_controller->action != 0x700)
        earth_boss_pose->frame = 0;
    gameplay_sfx_wrapper(0xAD, 6, (signed char)sfx_pan_at_fixed_x(encounter_actor->x));
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 20)) && frame < 23 &&
            earth_test_pose_region(&D_800A4C80) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            x = encounter_actor->x;
            g_player_controller->saved_entry = reaction_hazard_high_launch;
            g_player_controller->args[6] = x;
            actor_install_reaction((int)reaction_hazard_high_launch, g_player_controller);
            earth_boss->args[0] = 5;
            triggered = 1;
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}
