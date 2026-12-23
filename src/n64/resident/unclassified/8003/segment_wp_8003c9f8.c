#include "actors.h"
extern int controller_test_back_input(Controller *);
void actor_release_attachment(Controller *c);
extern u16 input_buttons_equal(Actor *, int, int);
extern void input_install_owner_action(int, int);
extern int evaluate_power_tier(int);
extern void special_slide_entry(void);
extern short special_lock;
extern int player_experience, game_clock, field_802E7230;
void special_try_slide(void)
{
    u16 action;
    if (controller_test_back_input(g_current_controller) == 0x4000) return;
    if (evaluate_power_tier(player_experience) < 2) return;
    if (input_buttons_equal(g_current_controller->actor, 200, 200) == 0x4000) return;
    action = g_player_controller->action;
    if (action == 0x210) return;
    if (!g_player_controller->health) return;
    if (action == 0x1E) return;
    if (action == 0x1F) return;
    if (action == 0x30F) return;
    if (special_lock == 1) return;
    if (game_clock - field_802E7230 < 0x40) return;
    actor_release_attachment(g_current_controller);
    input_install_owner_action(0, (int)special_slide_entry);
}
