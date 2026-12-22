#include "actors.h"
extern int controller_test_back_input(Controller *);
void func_80032AF8(Controller *c);
extern u16 input_buttons_equal(Actor *, int, int);
extern void func_80049D14(int, int);
extern int evaluate_power_tier(int);
extern void special_slide_entry(void);
extern short field_800BF308;
extern int field_8011200C, field_802C0CE8, field_802E7230;
void special_try_slide(void)
{
    u16 action;
    if (controller_test_back_input(g_current_controller) == 0x4000) return;
    if (evaluate_power_tier(field_8011200C) < 2) return;
    if (input_buttons_equal(g_current_controller->actor, 200, 200) == 0x4000) return;
    action = g_player_controller->action;
    if (action == 0x210) return;
    if (!g_player_controller->field654) return;
    if (action == 0x1E) return;
    if (action == 0x1F) return;
    if (action == 0x30F) return;
    if (field_800BF308 == 1) return;
    if (field_802C0CE8 - field_802E7230 < 0x40) return;
    func_80032AF8(g_current_controller);
    func_80049D14(0, (int)special_slide_entry);
}
