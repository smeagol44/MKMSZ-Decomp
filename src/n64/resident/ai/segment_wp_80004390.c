#include "action_calls.h"
#include "restart.h"
extern u16 *field_800A370C[];
extern u16 field_8009A864[];
extern u16 enemy_level_chance(u16 *);
extern void enemy_run_random_action(u16 *);
extern void func_80006854(void), func_80004DF4(void), func_8000BE30(void);
extern int func_800349C0(void), decision_test_player_approaching(void);

void enemy_band_near(void)
{
    int status, level;
    u16 *choice;
    if (g_player_controller->trait_flags & 0x1000) enemy_idle_random();
    if (g_current_controller->actor->kind == 11) {
        status = (u16)func_800349C0();
        if (status == 0x8000) {
            level = difficulty + g_current_controller->difficulty_bias;
            if (level >= 8 || (level >= 4 && (u16)enemy_level_chance(field_8009A864) == status))
                func_8000BE30();
            else
                func_80004DF4();
        }
    }
    choice = field_800A370C[g_current_controller->actor->kind];
    if ((u16)enemy_engage_chance() == 0x4000 || (g_current_controller->trait_flags & 0x10)) {
        enemy_run_random_action(choice);
        return;
    }
    if ((u16)decision_test_player_approaching() == 0x8000) {
        RESUME_WITH_TARGET(func_800069B0);
    } else {
        RESUME_WITH_TARGET(func_80006854);
    }
}
