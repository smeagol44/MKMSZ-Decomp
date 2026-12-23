#include "inventory.h"
#include "action_calls.h"
#include "restart.h"

extern void actor_remove_attachments(void), actor_apply_normal_palette(void), pickup_action(void);
extern void approach_reaction(void), history_push_attack(void), prison_bridge_boss_defeated(void);
extern byte input_map_empty[];
extern int gameplay_hold, field_800C25BC;
extern short field_802ECCC8, field_800C11B4, field_800C1F68, field_801AE47C;
extern u16 active_items;
extern Controller *prison_bridge_boss;

void wait_for_pickup_handoff(void)
{
    do {
        controller_wait(1);
    } while (g_player_controller->action != 0x303 || g_player_controller->airborne_ticks);
    gameplay_hold = 1;
    g_player_controller->request = 0;
    actor_apply_normal_palette();
    actor_remove_attachments();
    install_action(g_player_controller, pickup_action);
    controller_exit_current();
}

void quan_chi_defeat_player_process(void)
{
    g_player_controller->request = 0;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    do {
        controller_wait(1);
    } while (g_player_controller->action != 0x303);
    g_player_controller->request = 0;
    gameplay_hold = 1;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    actor_install_reaction((int)approach_reaction, g_player_controller);
    field_800C25BC = 1;
    controller_exit_current();
}

void reaction_reset_victim(void)
{
    Actor *actor = g_current_controller->actor;
    u16 flags;
    if (actor->kind == 4) {
        field_802ECCC8 = 0;
        field_800C11B4 = 0;
    }
    g_current_controller->combo_hits++;
    actor->acceleration_y = 0;
    if (g_current_controller->control_flags & 8) field_800C1F68 = 1;
    g_current_controller->control_flags |= 4;
    flags = g_player_controller->trait_flags;
    if (flags & PLAYER_EYE) {
        Actor *player = g_player_controller->actor;
        g_player_controller->trait_flags = flags & ~PLAYER_EYE;
        player->render &= ~0x4000;
        g_player_controller->actor->flags &= ~0x2000;
        g_player_controller->actor->red_scale = 128;
        g_player_controller->actor->green_scale = 128;
        active_items &= ~ITEM_USE_EYE;
        g_player_controller->actor->blue_scale = 128;
    }
    actor_remove_attachments();
    actor->flags = (actor->flags & ~0x1A4) | 0x18;
    g_current_controller->strike_index = 0;
    g_current_controller->field6C8 = 0;
    actor_clear_motion(actor);
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    special_lock = 1;
    history_push_attack();
}

void prison_bridge_boss_apply_damage(int amount)
{
    int delta = (int)((u32)amount * (6 - difficulty)) >> 2;
    u16 remaining;
    if (delta <= 0) delta = 1;
    remaining = prison_bridge_boss->health - delta;
    prison_bridge_boss->health = remaining;
    if ((short)remaining <= 0) {
        prison_bridge_boss->health = 0;
        if (g_current_controller != prison_bridge_boss) {
            install_action(prison_bridge_boss, prison_bridge_boss_defeated);
            return;
        }
        RESUME_WITH_TARGET(prison_bridge_boss_defeated);
    }
}

/* The inventory exit paths at 80073BD0..80073CAC launch one process
 * per pending effect. Each process clears its own displayed status bit. */
void expire_strength_urn(void)
{
    controller_wait(180);
    field_801AE47C = 0;
    active_items &= ~ITEM_USE_STRENGTH;
    controller_exit_current();
}

void expire_eye(void)
{
    Actor *player, *other, *last;
    controller_wait(1200);
    player = g_player_controller->actor;
    g_player_controller->trait_flags &= ~PLAYER_EYE;
    player->render &= ~0x4000;
    other = g_player_controller->actor;
    other->flags &= ~0x2000;
    g_player_controller->actor->red_scale = 128;
    g_player_controller->actor->green_scale = 128;
    last = g_player_controller->actor;
    active_items &= ~ITEM_USE_EYE;
    last->blue_scale = 128;
    controller_exit_current();
}

void expire_formula_on_zero_health(void)
{
    do {
        controller_wait(1);
    } while (g_player_controller->health);
    g_player_controller->trait_flags &= ~PLAYER_FORMULA;
    active_items &= ~ITEM_USE_FORMULA;
    controller_exit_current();
}

void expire_shield(void)
{
    controller_wait(1800);
    active_items &= ~ITEM_USE_SHIELD;
    g_player_controller->trait_flags &= ~PLAYER_SHIELD;
    controller_exit_current();
}
