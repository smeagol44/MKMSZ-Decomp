#include "action_calls.h"
#include "restart.h"
extern Controller *field_801AE548;
extern void animation_play_primary(u16, short), func_80053028(int, int, int, int), fighter_play_landing_sound(void);
extern void animation_repeat_get_up_phase(u16, u16), fighter_run_defeat(void), monk_drop_weapon(Actor *),
    grunt_drop_weapon(Actor *);
extern int field_8011200C, field_8009F7C0[];

void fighter_defeat_process(void)
{
    int reward;
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    func_80053028(0, (int)reaction_airborne_knockdown, 1, 0);
    if (g_current_controller->actor->kind == 11) {
        if (g_current_controller == field_801AE548) field_801AE548 = 0;
        reward = field_8009F7C0[g_current_controller->actor->kind];
        g_current_controller->action = 0x502;
        field_8011200C += reward * 12 >> 8;
        RESUME_WITH_TARGET(fighter_run_defeat);
    }
    animation_play_primary(5, 30);
    if (g_current_controller == field_801AE548) field_801AE548 = 0;
    reward = field_8009F7C0[g_current_controller->actor->kind];
    g_current_controller->action = 0x502;
    field_8011200C += reward * 12 >> 8;
    fighter_play_landing_sound();
    animation_repeat_get_up_phase(3, 1);
    RESUME_WITH_TARGET(fighter_run_defeat);
}
