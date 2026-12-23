#include "action_calls.h"
#include "actors.h"

typedef struct {
    byte pad[0x50];
    int strike20;
} ActionView50;
extern ActionView50 *field_800AF340[];
extern volatile u16 field_800BF2EE;
extern short field_802E83E0;
extern void special_ice_impact(void), player_afterimages(void);
extern void actor_start_run(void), actor_apply_normal_palette(void), actor_apply_frozen_palette(void);
extern int strike_query(int, int);
extern int evaluate_power_tier(int n);
extern int field_8011200C;

void player_freeze_on_contact(void)
{
    int i;
    volatile u16 *flag;
    g_current_controller->action = 30;
    action_begin(g_current_controller->actor);
    g_player_controller->mana -= 0x80;
    gameplay_sfx_wrapper(0x4C, 0, sfx_pan_from_view());
    g_current_controller->arg0 = g_current_controller->actor->x;
    g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y + 0x5000);
    g_current_controller->args[0] = g_current_controller->actor->z;
    controller_clone_alloc(0x100, special_ice_impact);
    g_current_controller->arg0 = 0x1B;
    controller_clone_alloc(0x123, player_afterimages);
    actor_start_run();
    field_802E83E0 = 30;
    g_current_controller->action = 30;
    actor_apply_frozen_palette();
    for (i = 0; (flag = &field_800BF2EE, *flag & 0x10) && i < 30; i++) {
        animation_rate_advance();
        if ((u16)strike_query(field_800AF340[g_current_controller->actor->kind]->strike20, 0) == 0x8000) {
            g_current_controller->arg0 = g_current_controller->actor->x;
            g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y + 0x5000);
            g_current_controller->args[0] = g_current_controller->actor->z;
            controller_clone_alloc(0x100, special_ice_impact);
        }
        controller_wait(1);
    }
    /* A cancelled trail checks its request only after a full ring. */
    if (i != 30) {
        Controller *c = controller_find_masked(0x123, 0xFFFF);
        if (c)
            c->arg0 = 0;
    }
    actor_apply_normal_palette();
    action_exit(g_current_controller->actor);
}

int can_freeze_on_contact(void) {
    if (g_player_controller->mana < 0x80 || evaluate_power_tier(field_8011200C) < 8) return 0x4000;
    return 0x8000;
}
