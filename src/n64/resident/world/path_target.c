#include "action_calls.h"
#include "stage_path.h"

extern void enemy_try_throw_counter(Controller *c);
extern int actor_faces_actor(Actor *a, Actor *b);
extern int fighter_wall_behind(Controller *c, int limit, int arg2);
extern int actor_pair_spans_block(Actor *, Actor *);
extern u16 field_802C0C7C;

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define X(a) ((a)->x >> 8)
#define Y(a) ((a)->y >> 8)

int throw_find_target(Actor *actor, int input)
{
    /* The full input stays in s0 through the first call. Only the
     * masked value in s3 survives the controller loop calls. */
    register int limit __asm__("$16") = input;
    Controller *c;
    Actor *other;
    int i, distance;
    register int max __asm__("$19");

    if (field_802C0C7C)
        return 0x4000;
    if (fighter_wall_behind(g_current_controller, 200, 1) == 0x8000)
        return 0x4000;
    if (g_current_controller != g_player_controller) {
        if (g_player_controller->floor_index != g_current_controller->floor_index)
            return 0x4000;
        distance = ABS(X(g_current_controller->actor) - X(g_player_controller->actor));
        if (distance < (limit & 0xFFFF)) {
            field_802C194C = g_player_controller;
            return 0x8000;
        }
    }

    i = 0;
    max = limit & 0xFFFF;
    for (; i < 2; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (!c)
            continue;
        if (g_player_controller->floor_index != c->floor_index)
            continue;
        other = c->actor;
        if (other->flags & 8)
            continue;
        if (other->flags & 0x100)
            continue;
        if (c->action == 0x502)
            continue;
        if (c->action == 0x304)
            continue;
        if (other->y < c->floor_y)
            continue;
        distance = ABS(Y(g_current_controller->actor) - Y(other));
        if (distance > 0x80)
            continue;
        if (actor->path_id && other->path_id) {
            /* Use the supplied actor's segment scale even when the two
             * one-based record indices differ. */
            distance = ABS((int)(g_current_controller->actor->path_position - other->path_position));
            distance = ((int)((u32)distance << 8) /
                field_802C0FA8[(int)actor->path_id - 1].scale[PATH_SEGMENT(actor)]) >> 4;
        } else {
            distance = ABS(X(g_current_controller->actor) - X(other));
        }
        if (distance > max)
            continue;
        if ((u16)actor_faces_actor(g_current_controller->actor, other) == 0x4000)
            continue;
        if ((u16)actor_faces_actor(other, g_current_controller->actor) == 0x4000)
            continue;
        if (actor_pair_spans_block(other, g_current_controller->actor))
            return 0x4000;
        if (g_current_controller == g_player_controller)
            enemy_try_throw_counter(c);
        if (c->incoming_action == 0x504)
            continue;
        if ((c->actor->kind == 0xB) | (c->actor->kind == 0x1D))
            continue;
        field_802C194C = c;
        c->incoming_action = 0x504;
        return 0x8000;
    }
    return 0x4000;
}
