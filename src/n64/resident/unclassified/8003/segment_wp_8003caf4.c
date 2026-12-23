#include "actors.h"

extern int controller_test_back_input(Controller *c);
extern void actor_release_attachment(Controller *c);
extern u16 input_buttons_equal(Actor *a, int x, int y);
extern void input_install_owner_action(int a, void *b);
extern int evaluate_power_tier(int v);
extern void D_8005A5C0(void);
extern short special_lock;
extern int player_experience;
extern int game_clock;
extern int field_802E7230;

void special_try_super_slide(void)
{
    u16 action;

    if (controller_test_back_input(g_current_controller) == 0x4000)
        return;
    if (evaluate_power_tier(player_experience) < 7)
        return;
    if (input_buttons_equal(g_current_controller->actor, 0x98, 0x98) == 0x4000)
        return;
    action = g_player_controller->action;
    if (action == 0x215) return;
    if (action == 0x1E) return;
    if (action == 0x1F) return;
    if (action == 0x30F) return;
    if (special_lock == 1)
        return;
    if (game_clock - field_802E7230 < 0x40)
        return;
    if (g_player_controller->mana < 0x60)
        return;
    actor_release_attachment(g_current_controller);
    input_install_owner_action(0, D_8005A5C0);
}
