#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"
extern Actor *field_802C1900;
extern Controller *field_800C11CC;
extern int field_802E829C;
extern EncounterRegion D_800A4C38;
extern void func_8004EF08(void);
extern void func_80067CD0(int, int);
void earth_boss_long_strike(void)
{
    u16 damage;
    int triggered = 0, frame, x;
    u32 *stream, word;
    damage = 0x19;
    func_80067CD0(field_802E829C, 0xA);
    stream = (u32 *)g_current_controller->stream;
    field_8010BCA0->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 13)) && frame < 17 &&
            earth_test_pose_region(&D_800A4C38) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            x = field_802C1900->x;
            g_player_controller->saved_entry = func_8004EF08;
            g_player_controller->args[6] = x;
            actor_install_reaction((int)func_8004EF08, g_player_controller);
            field_800C11CC->args[0] = 5;
            triggered = 1;
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}
