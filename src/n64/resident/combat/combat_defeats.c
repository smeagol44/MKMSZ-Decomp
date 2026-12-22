#include "action_calls.h"
#include "restart.h"
extern Controller *field_801AE548;
extern void animation_play_primary(u16, short), func_80053028(int, int, int, int), fighter_play_landing_sound(void);
extern void func_8005480C(u16, u16), func_80056D50(void), func_800572C4(Actor *),
    func_80057478(Actor *);
extern int field_8011200C, field_8009F7C0[];

void fighter_defeat_process(void)
{
    int reward;
    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    func_80053028(0, (int)reaction_airborne_knockdown, 1, 0);
    if (g_current_controller->actor->field78 == 11) {
        if (g_current_controller == field_801AE548) field_801AE548 = 0;
        reward = field_8009F7C0[g_current_controller->actor->field78];
        g_current_controller->action = 0x502;
        field_8011200C += reward * 12 >> 8;
        RESUME_WITH_TARGET(func_80056D50);
    }
    animation_play_primary(5, 30);
    if (g_current_controller == field_801AE548) field_801AE548 = 0;
    reward = field_8009F7C0[g_current_controller->actor->field78];
    g_current_controller->action = 0x502;
    field_8011200C += reward * 12 >> 8;
    fighter_play_landing_sound();
    func_8005480C(3, 1);
    RESUME_WITH_TARGET(func_80056D50);
}
