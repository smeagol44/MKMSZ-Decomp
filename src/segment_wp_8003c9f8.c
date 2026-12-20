#include "actors.h"
extern int func_8002B6F4(Controller *);
void func_80032AF8(Controller *c);
extern u16 func_8003CCA8(Actor *, int, int);
extern void func_80049D14(int, int);
extern int evaluate_power_tier(int);
extern void func_8003CFAC(void);
extern short field_800BF308;
extern int field_8011200C, field_802C0CE8, field_802E7230;
void func_8003C9F8(void)
{
    u16 action;
    if (func_8002B6F4(g_current_controller) == 0x4000) return;
    if (evaluate_power_tier(field_8011200C) < 2) return;
    if (func_8003CCA8(g_current_controller->actor, 200, 200) == 0x4000) return;
    action = g_player_controller->action;
    if (action == 0x210) return;
    if (!g_player_controller->field654) return;
    if (action == 0x1E) return;
    if (action == 0x1F) return;
    if (action == 0x30F) return;
    if (field_800BF308 == 1) return;
    if (field_802C0CE8 - field_802E7230 < 0x40) return;
    func_80032AF8(g_current_controller);
    func_80049D14(0, (int)func_8003CFAC);
}
