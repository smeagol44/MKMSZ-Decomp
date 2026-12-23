#include "action_calls.h"
#include "restart.h"
extern u16 *field_800A370C[];
extern u16 field_8009A864[];
extern u16 enemy_level_chance(u16 *);
extern void enemy_run_random_action(u16 *);
extern void enemy_act_jump_toward(void), enemy_act_retreat_short(void), enemy_act_rising_strikes(void);
extern int player_is_low(void), decision_test_player_approaching(void);

void enemy_band_near(void)
{
    int status, level;
    u16 *choice;
    if (g_player_controller->trait_flags & 0x1000) enemy_idle_random();
    if (g_current_controller->actor->kind == 11) {
        status = (u16)player_is_low();
        if (status == 0x8000) {
            level = difficulty + g_current_controller->difficulty_bias;
            if (level >= 8 || (level >= 4 && (u16)enemy_level_chance(field_8009A864) == status))
                enemy_act_rising_strikes();
            else
                enemy_act_retreat_short();
        }
    }
    choice = field_800A370C[g_current_controller->actor->kind];
    if ((u16)enemy_engage_chance() == 0x4000 || (g_current_controller->trait_flags & 0x10)) {
        enemy_run_random_action(choice);
        return;
    }
    if ((u16)decision_test_player_approaching() == 0x8000) {
        RESUME_WITH_TARGET(enemy_act_jump_attack);
    } else {
        RESUME_WITH_TARGET(enemy_act_jump_toward);
    }
}
