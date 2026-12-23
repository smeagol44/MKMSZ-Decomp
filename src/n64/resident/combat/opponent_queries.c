/* Finding the opponent and testing side, facing and range. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "actors.h"
#include "inventory.h"
#include "damage.h"

extern void history_push_attack(void);
extern int D_8009F740;
extern Controller *controller_find_masked(u16 type, u16 mask);
extern Controller *player_find_nearest_opponent(void);
extern byte bridge_boss_active;
extern int prison_bridge_boss_active;
extern Actor *bridge_boss_actor;
extern Actor *encounter_actor;
extern int controller_opponent_side(Controller *);
extern int actor_faces_actor(Actor *a, Actor *b);
extern Controller *D_802ECE20;

int controller_apply_damage(Controller *c, u16 *damage)
{
    Actor *a = c->actor;
    if (D_8009F740 != 0 && c == g_player_controller)
        *damage = 0;
    if (c->action == ACTION_HELD)
        *damage = 0;
    if (a->flags & 0x800)
        *damage >>= 1;
    if (c->trait_flags & PLAYER_FORMULA)
        *damage >>= 1;
    if (c->trait_flags & PLAYER_SHIELD)
        *damage = 0;
    if (c->actor->kind == 0x1D)
        *damage = 0;
    /* Keep the halfword wrap before the signed comparison. */
    c->health -= *damage;
    if ((short)c->health <= 0) {
        c->health = 0;
        return DAMAGE_HP_DEPLETED;
    }
    return DAMAGE_HP_REMAINING;
}

int player_opponent_in_close_range(void)
{
    int i, d, p, q;
    Controller *c;
    Actor *a, *b;

    for (i = 0; i < 2; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c == 0)
            continue;
        if (c->action == 0x502)
            continue;
        if (c->health == 0)
            continue;
        a = D_802ECE20->actor;
        b = c->actor;
        p = a->y >> 8;
        d = p - (b->y >> 8);
        if (d < 0)
            d = (b->y >> 8) - p;
        if (d > 0x80)
            continue;
        p = a->x >> 8;
        d = p - (b->x >> 8);
        if (d < 0)
            d = (b->x >> 8) - p;
        if (d > 0x50)
            continue;
        if ((actor_faces_actor(a, b) & 0xFFFF) == 0x4000)
            continue;
        if (c->actor->y < c->floor_y)
            continue;
        return 0x8000;
    }
    return 0x4000;
}

int player_opponent_in_close_range_b(void)
{
    int i, d, p, q;
    Controller *c;
    Actor *a, *b;

    for (i = 0; i < 2; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c == 0)
            continue;
        if (c->action == 0x502)
            continue;
        if (c->health == 0)
            continue;
        a = D_802ECE20->actor;
        b = c->actor;
        p = a->y >> 8;
        d = p - (b->y >> 8);
        if (d < 0)
            d = (b->y >> 8) - p;
        if (d > 0x80)
            continue;
        p = a->x >> 8;
        d = p - (b->x >> 8);
        if (d < 0)
            d = (b->x >> 8) - p;
        if (d > 0x50)
            continue;
        if ((actor_faces_actor(a, b) & 0xFFFF) == 0x4000)
            continue;
        if (c->actor->y < c->floor_y)
            continue;
        return 0x8000;
    }
    return 0x4000;
}

Controller *player_find_nearest_opponent(void)
{
    Controller *found = 0;
    int best = 0x7FFFFFFF;
    int i;
    Controller *c;
    for (i = 0; i < 2; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c) {
            if (((c->actor->x - g_player_controller->actor->x) < 0
                     ? (g_player_controller->actor->x - c->actor->x)
                     : (c->actor->x - g_player_controller->actor->x)) < best) {
                best = c->actor->x - g_player_controller->actor->x;
                if (best < 0) best = g_player_controller->actor->x - c->actor->x;
                found = c;
            }
        }
    }
    return found;
}

int controller_opponent_side(Controller *c)
{
    Controller *o;
    if (c != g_player_controller) {
        if (c->actor->x < g_player_controller->actor->x) return 0x8000;
        return 0x4000;
    }
    o = player_find_nearest_opponent();
    if (!o) {
        if (bridge_boss_active) {
            if (bridge_boss_actor->x > g_player_controller->actor->x) return 0x8000;
            return 0x4000;
        }
        if (prison_bridge_boss_active) {
            if (encounter_actor->x > g_player_controller->actor->x) return 0x8000;
            return 0x4000;
        }
        return 0x5555;
    }
    if (o->actor->x > c->actor->x) return 0x8000;
    return 0x4000;
}

int controller_opponent_side_inverted(Controller *c)
{
    if ((u16)controller_opponent_side(c) == 0x8000) return 0x4000;
    return 0x8000;
}

int actor_faces_player(void)
{
    int facing;
    Actor *actor;
    facing = 0;
    actor = g_current_controller->actor;
    if (g_current_controller->trait_flags & 1) {
        facing = ((int)player_actor->path_position < (int)actor->path_position) << 4;
    } else if (player_actor->x < actor->x) {
        facing = 0x10;
    }
    if ((actor->render & 0x10) == facing) return 0x8000;
    return 0x4000;
}

int player_faces_current(void)
{
    u16 side = (player_actor->x < g_current_controller->actor->x) << 4;
    if ((player_actor->render & 0x10) == side)
        return 0x4000;
    return 0x8000;
}

int actor_faces_actor(Actor *a, Actor *b)
{
    int facing = 0;
    if (a->path_id && b->path_id)
        facing = ((int)a->path_position > (int)b->path_position) << 4;
    else if (a->x > b->x)
        facing = 0x10;
    if ((a->render & 0x10) == facing)
        return 0x8000;
    return 0x4000;
}

int actor_history_side(Actor *a) { if (a->render & 0x10) return 0x4000; return 0x8000; }

void action_record_for_opponent(u16 arg0)
{
    Controller *temp_s0;
    Controller *temp_v0;

    temp_s0 = g_current_controller;
    temp_v0 = temp_s0->opponent;
    g_current_controller = temp_v0;
    temp_v0->incoming_action = arg0;
    history_push_attack();
    g_current_controller = temp_s0;
}
