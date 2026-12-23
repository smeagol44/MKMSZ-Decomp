#include "floor_contact.h"
#include "action_calls.h"
#include "stage_path.h"
#include "moving_record.h"
#include "scene_block.h"

extern int D_80290998, D_802C0D58, field_801AE6F0, field_802C1884;
extern short D_802ECD80;
extern signed char scene_floor_active[], scene_block_active[];
extern ContactFloor *scene_floors;
extern void fighter_fall_process(void);
int actor_resolve_block_contact(Block *, Actor *, Controller *);
extern int actor_check_rope_contact(MovingRecord *, Actor *, int, Controller *);

#define FLOOR_FLAGS(i) (*(u32 *)((u32)scene_floors + (i) * sizeof(ContactFloor) + 0x94))
#define WORD_AT(p, n) (*(int *)((byte *)(p) + (n)))

void actor_update_stage_contacts(Actor *actor, int arg1, int arg2)
{
    int i, found = 0;
    Controller *c;

    /* Both callers pass -0x1000 and 0x1000, unused here. */
    if (actor == player_actor) {
        c = g_player_controller;
    } else {
        for (i = 0; i < 2; i++) {
            c = controller_find_masked(i + 2, 0xFFFF);
            if (c && c->actor == actor)
                break;
        }
        /* The final lookup may return another actor. Only null exits. */
        if (!c)
            return;
    }
    if (c->action == 0x504)
        return;
    if (c->rope_cooldown)
        c->rope_cooldown--;
    if (c == g_player_controller && !(actor->flags & 0x4000) && c->health) {
        for (i = 0; i < moving_record_count && !c->rope_cooldown; i++) {
            found = actor_check_rope_contact(&moving_records[i], actor, i, c);
            if (found)
                break;
        }
        if (!found && c->rope_attached) {
            c->rope_attached = 0;
            if (!WORD_AT(actor, 0xF4))
                install_action(c, fighter_fall_process);
            c->floor_y = 0x7FBC00;
            return;
        }
    }
    if (!found || c->rope_attached) {
        field_802C1884 = 0x7FFF0000;
        D_802ECD80 = 0;
        for (i = 0; i < D_80290998; i++) {
            if (scene_floor_active[i]) {
                found = actor_resolve_floor_contact(&scene_floors[i], actor, c, i);
                if (found)
                    break;
            }
        }
        if (found) {
            /* An earlier rope result can survive the floor loop. Read at
             * the original byte offset even if the loop reached its end. */
            if ((FLOOR_FLAGS(i) & 0xF00) == 0x200)
                D_802ECD80 = 1;
        } else {
            if (!c->rope_attached) {
                for (i = 0; i < field_801AE6F0; i++) {
                    found = path_try_attach_actor(&stage_motion_path[i], actor, c, i);
                    if (found)
                        break;
                }
            }
            /* This word tests both attachment and the airborne counter. */
            if (!found && !WORD_AT(c, 0x6B0)) {
                c->floor_y = 0x7FBC00;
                if (!WORD_AT(actor, 0xF4))
                    install_action(c, fighter_fall_process);
            }
        }
    }
    c->side_contact = 0;
    if (!(actor->flags & 0x8000)) {
        for (i = 0; i < D_802C0D58; i++) {
            if (scene_block_active[i] && actor_resolve_block_contact(&scene_blocks[i], actor, c))
                break;
        }
    }
    actor_sample_floor_y(actor);
    if (!c->rope_attached) {
        if (actor->render & 0x800)
            actor->velocity_y += (int)actor->acceleration_y >> 1;
        else
            actor->velocity_y += actor->acceleration_y * 2;
    }
}

int actor_pair_spans_block(Actor *a, Actor *b)
{
    int i, left, right, top, bottom;
    /* The only writes are consecutive edge values to sp+0. */
    volatile int edge;

    for (i = 0; i < D_802C0D58; i++) {
        if (!scene_block_active[i])
            continue;
        right = scene_blocks[i].x;
        top = scene_blocks[i].y;
        left = right - (scene_blocks[i].width >> 1);
        right = right + (scene_blocks[i].width >> 1);
        bottom = top;
        top = top - scene_blocks[i].height;
        if ((a->y >> 8) < top || (a->y >> 8) > bottom)
            continue;
        if ((b->y >> 8) < top || (b->y >> 8) > bottom)
            continue;
        if ((a->previous_x >> 8) <= left && (b->previous_x >> 8) >= right) {
            edge = right;
            edge = left;
            return 1;
        }
        if ((b->previous_x >> 8) <= left && (a->previous_x >> 8) >= right) {
            edge = left;
            edge = right;
            return 1;
        }
    }
    return 0;
}

extern int field_802E722C, actor_top_fixed(Actor *);
extern void actor_reduce_block_push(Actor *, int);

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define FIXED(x) ((int)((u32)(x) << 8))

int actor_resolve_block_contact(Block *block, Actor *actor, Controller *c)
{
    /* Stock leaves sp+0x10 through sp+0x3F untouched. */
    byte unused[0x30];
    int x, prevX;
    int left, right, front, back, bottom, top, direction, dy;

    field_802E722C = ABS(actor_top_fixed(actor) - actor->y - FIXED(actor->body_height * 2));
    back = block->z;
    right = block->x;
    bottom = block->y;
    front = back - (block->width >> 1);
    back = back + (block->width >> 1);
    left = right - (block->width >> 1);
    right = right + (block->width >> 1);
    top = bottom - block->height;
    if ((actor->x >> 8) < left || (actor->x >> 8) > right)
        return 0;
    if ((actor->y >> 8) < top)
        return 0;
    if (c->rope_attached) {
        if ((actor->y >> 8) > bottom && (actor->y >> 8) - actor->body_height * 2 > bottom)
            return 0;
    } else if ((actor->y >> 8) > bottom && (actor->y >> 8) - (field_802E722C >> 8) > bottom)
        return 0;
    if ((actor->z >> 8) < front || (actor->z >> 8) > back)
        return 0;
    x = actor->x;
    prevX = actor->previous_x;
    dy = actor->y - actor->previous_y;
    if ((block->flags & 0x8000) &&
        prevX > FIXED(left) && prevX < FIXED(right) &&
        actor->previous_y > FIXED(top) && actor->previous_y < FIXED(bottom)) {
        if (x < FIXED(block->x))
            actor->x = x - 0x1000;
        else
            actor->x = x + 0x1000;
        return 1;
    }
    if (c->rope_attached) {
        if (dy <= 0 && actor->y - FIXED(actor->body_height * 2) <= FIXED(bottom) &&
            actor->previous_x >= FIXED(left) && actor->previous_x <= FIXED(right)) {
            actor->velocity_y = 0;
            actor->previous_y = actor->y;
            actor->y = FIXED(bottom + 1) + FIXED(actor->body_height * 2);
            g_player_controller->rope_partner->previous_rope_distance = g_player_controller->rope_partner->rope_distance;
            g_player_controller->rope_partner->rope_distance += (player_actor->y - player_actor->previous_y) >> 8;
            return 1;
        }
    }
    if ((actor->previous_y >= FIXED(bottom) || actor->previous_y - field_802E722C >= FIXED(bottom)) &&
        actor->previous_x >= FIXED(left) && actor->previous_x <= FIXED(right) &&
        (block->flags & 0x4000)) {
        actor->y = actor->previous_y = FIXED(bottom + 1) + field_802E722C;
        if (!(block->flags & 0x2000))
            actor->velocity_y = 1;
        return 1;
    }
    if (ABS(left - (actor->x >> 8)) > ABS(right - (actor->x >> 8)))
        direction = -1;
    else
        direction = 1;
    if (direction > 0 && actor->x > FIXED(left)) {
        if (c->action == 0x504) {
            actor->x = actor->previous_x;
            return 1;
        }
        c->side_contact = 1;
        actor->x = actor->previous_x = FIXED(left - 1);
        if (c->rope_attached) {
            if (WORD_AT(c->rope_partner, 0x65C) > 0)
                WORD_AT(c->rope_partner, 0x65C) = 0;
            WORD_AT(c->rope_partner, 0x660) = left - 1;
        }
        if (c->airborne_ticks)
            actor_reduce_block_push(actor, 0x10000);
        return 1;
    }
    if (direction < 0 && actor->x < FIXED(right)) {
        if (c->action == 0x504) {
            actor->x = actor->previous_x;
            return 1;
        }
        c->side_contact = 1;
        actor->x = actor->previous_x = FIXED(right + 1);
        if (c->rope_attached) {
            if (WORD_AT(c->rope_partner, 0x65C) < 0)
                WORD_AT(c->rope_partner, 0x65C) = 0;
            WORD_AT(c->rope_partner, 0x660) = right + 1;
        }
        if (c->airborne_ticks)
            actor_reduce_block_push(actor, 0x10000);
        return 1;
    }
    return 0;
}
