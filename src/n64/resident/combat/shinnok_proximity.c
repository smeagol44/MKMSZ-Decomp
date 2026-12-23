/* Shinnok: keeping his distance and the effect around him. */
#include "action_calls.h"

extern void actor_set_velocity_toward_opponent(Controller *, Actor *, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern int shinnok_turn_to_player(int, int);
extern void shinnok_hover_step(int, int, int);
extern u16 amulet_flag;
extern int *strike_lists_by_kind[];
extern u16 strike_query(int a, u16 b);
extern void sfx_play_panned(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);

/* 8000B8A0 supplies the owner, 8004889C saves the original actor and
 * then restarts the child here. +0x684 serves as a word flag in the owner. */
void shinnok_proximity_effect_run(void)
{
    Actor *self = g_current_controller->actor;
    Controller *owner = (Controller *)g_current_controller->field694;
    Actor *source = (Actor *)g_current_controller->field698;
    int distance, delta;
    Controller *projectile;
    int ticks, cooldown;

    for (;;) {
        self->y = source->y - 0x25800;
        do {
            controller_wait(1);
            delta = source->x - g_player_controller->actor->x;
            if (delta < 0)
                delta = g_player_controller->actor->x - source->x;
            distance = delta >> 8;
            projectile = controller_find_masked(0x700, 0xFFFF);
        } while (((distance >= 300) & (projectile == 0)) ||
                 owner->action == 0x21 || *(short *)&amulet_flag != 0);

        animation_select_stream(1, 5);
        if (projectile)
            g_current_controller->stream += 8;
        sfx_play_panned(0x1E6, 0, sfx_pan_from_view());
        animation_rate_init(3);
        ticks = 0;
        cooldown = 0;
        do {
            g_current_controller->airborne_ticks = 1;
            self->render = source->render & ~0x1000;
            if (source->render & 0x10)
                self->x = source->x - 0x1C00;
            else
                self->x = source->x + 0x1C00;
            self->y = source->y - 0xA00;
            self->z = source->z - 1;
            animation_rate_advance();
            controller_wait(1);
            if (cooldown == 0) {
                if (strike_query(strike_lists_by_kind[self->kind][0x18], 0) == 0x8000) {
                    cooldown = 10;
                    sfx_play_panned(0x1E5, 0, sfx_pan_from_view());
                    owner->field684 = (Controller *)1;
                }
            } else {
                cooldown--;
            }
            delta = source->x - g_player_controller->actor->x;
            if (delta < 0)
                delta = g_player_controller->actor->x - source->x;
            distance = delta >> 8;
            projectile = controller_find_masked(0x700, 0xFFFF);
            ticks++;
        } while ((((distance < 300) | (projectile != 0)) || ticks < 20) &&
                 owner->action != 0x21 && *(short *)&amulet_flag == 0);
        sfx_stop_descriptor(0x1E6);
        animation_select_second_phase(0x46);
        animation_play_phase(3);
    }
}

void shinnok_adjust_distance(int arg0, int arg1)
{
    Actor *actor = g_current_controller->actor;
    int d, diff;
    diff = actor->x - g_player_controller->actor->x;
    if (diff < 0)
        diff = g_player_controller->actor->x - actor->x;
    d = diff >> 8;
    if (d >= 0x155) {
        animation_select_stream(0, 1);
        actor_set_velocity_toward_opponent(g_current_controller, actor, 0x18000);
        do {
            animation_advance((byte *)actor);
            if ((shinnok_turn_to_player(arg0, arg1) & 0xFFFF) == 0x8000)
                break;
            shinnok_hover_step(arg0, arg1, 2);
            diff = actor->x - g_player_controller->actor->x;
            if (diff < 0)
                diff = g_player_controller->actor->x - actor->x;
            d = diff >> 8;
        } while (d >= 0x105);
    } else if (d < 0xFA) {
        animation_select_stream(0, 2);
        actor_set_velocity_from_opponent(g_current_controller, actor, 0x18000);
        do {
            animation_advance((byte *)actor);
            if ((shinnok_turn_to_player(arg0, arg1) & 0xFFFF) == 0x8000)
                break;
            shinnok_hover_step(arg0, arg1, 2);
            diff = actor->x - g_player_controller->actor->x;
            if (diff < 0)
                diff = g_player_controller->actor->x - actor->x;
            d = diff >> 8;
        } while (d < 0x190);
    }
    actor_clear_motion(actor);
    animation_select_stream(0, 0);
}
