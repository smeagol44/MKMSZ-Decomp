#include "actors.h"

extern int controller_test_back_input(Controller *c);
extern void actor_release_attachment(Controller *c);
extern u16 input_buttons_equal(Actor *a, int x, int y);
extern void input_run_combo_entry(int a, void *b);
extern int evaluate_power_tier(int v);
extern void D_8005A5C0(void);
extern short field_800BF308;
extern int field_8011200C;
extern int field_802C0CE8;
extern int field_802E7230;

void special_try_super_slide(void)
{
    u16 action;

    if (controller_test_back_input(g_current_controller) == 0x4000)
        return;
    if (evaluate_power_tier(field_8011200C) < 7)
        return;
    if (input_buttons_equal(g_current_controller->actor, 0x98, 0x98) == 0x4000)
        return;
    action = g_player_controller->action;
    if (action == 0x215) return;
    if (action == 0x1E) return;
    if (action == 0x1F) return;
    if (action == 0x30F) return;
    if (field_800BF308 == 1)
        return;
    if (field_802C0CE8 - field_802E7230 < 0x40)
        return;
    if (g_player_controller->mana < 0x60)
        return;
    actor_release_attachment(g_current_controller);
    input_run_combo_entry(0, D_8005A5C0);
}
