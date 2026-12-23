#include "action_calls.h"
#include "actor_slots.h"

extern int D_801AE450, field_800A1690, field_8009A948;
extern int view_scale, view_divisor, view_offset;

/* 80028408 and actor_list_remove relink pool entries. Removal leaves
 * the controller's actor and the actor's position and slot intact. */
static inline void remove_pair(Controller *c)
{
    actor_list_remove(c->actor, &active_actors);
    controller_remove(c);
}

void actor_cull_outside_view(Controller *c)
{
    Actor *actor = c->actor;
    int dx = g_player_controller->actor->x - actor->x;
    int scale, centerX, centerY, w, h, left, right, top, bottom;
    int kind;

    if (dx < 0)
        dx = actor->x - g_player_controller->actor->x;
    scale = view_scale / view_divisor;
    w = scale * 160;
    h = scale * 120;
    centerX = -view_offset;
    centerY = -field_8009A948;
    left = centerX - w - 1600;
    top = centerY - h - 320;
    right = centerX + w + 1600;
    bottom = centerY + h + 320;
    if (!(c->trait_flags & 4)) {
        kind = actor->kind;
        if (kind == 0x12)
            return;
        if (kind == 0x1C)
            return;
        if (kind == 8)
            return;
        if (kind == 7)
            return;
        if (((c->action == 0x502) & (dx > 0x1F400)) &&
            !(c->field69C & 0x8000) && D_801AE450 != 1) {
            if (c->action == 0x502) {
                field_801AE720[c->actor->spawn_slot].count--;
            } else {
                field_801AE720[c->actor->spawn_slot].count--;
                field_801AE720[c->actor->spawn_slot].value++;
            }
            remove_pair(c);
        }
        if ((c->actor->y >> 8) > bottom && field_800A1690) {
            field_801AE720[c->actor->spawn_slot].count--;
            remove_pair(c);
        } else if ((c->actor->x >> 8) > right || (c->actor->x >> 8) < left ||
                   (c->actor->y >> 8) > bottom || (c->actor->y >> 8) < top) {
            field_801AE720[c->actor->spawn_slot].count--;
            field_801AE720[c->actor->spawn_slot].value++;
            remove_pair(c);
        }
    }
}
