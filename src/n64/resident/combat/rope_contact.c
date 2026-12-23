#include "action_calls.h"
#include "moving_record.h"
#include "matrix_ops.h"
extern int project_x_from_y(int *, int *, int);
extern void player_catch_floor_end_process(void);

#define LOOKUP() controller_find_masked(index + 0x180, 0xFFFF)
#define X (actor->x >> 8)
#define LAST_X (actor->previous_x >> 8)
#define NEAR (X - rope_x >= 0 ? X - rope_x < 32 : rope_x - X < 32)

/* Called from the player contact scan with r == &moving_records[index].
 * Active ropes assume an initialized working copy, a live 0x180 + index
 * controller and valid links. A new attachment also needs actor bounds. */
int actor_check_rope_contact(MovingRecord *r, Actor *actor, int index, Controller *c)
{
    int v[4], unit[4], position[4], origin[4], axis[4], normal[4];
    int pad70[8], motion[4], padA0[22];
    register int i __asm__("$4");
    register int offset __asm__("$16");
    int rope_x, height;
    int previous;
    Bounds *bounds;
    register int incoming __asm__("$16");
    Controller *rope;

    if (!r->active)
        goto missed;
    position[0] = X;
    position[1] = actor->y >> 8;
    position[2] = 0;
    if (position[1] < r->y + r->points[0].dy ||
        position[1] > r->y + r->points[r->count - 1].dy + 96)
        return c->rope_attached != 0;

    /* 80024CA8 also carries index in s0. In the first 96 units no
     * point may qualify, leaving that *rope* index as previous. A scan
     * through the last point can read slot count. Both indexes fit
     * the physical 16 slots in the stock stages. */
    __asm__("" : "=r"(incoming));
    previous = incoming;
    for (i = 0; i < r->count; i = previous + 1) {
        if (position[1] - 96 < r->y + r->points[i].dy)
            break;
        previous = i;
    }
    if (c->rope_attached) {
        register int dx __asm__("$3");
        dx = r->points[i].dx;
        dx -= r->points[previous].dx;
        v[0] = dx;
        v[1] = r->points[i].dy - r->points[previous].dy;
        v[2] = 0;
        vector_normalize_q12_word(v, unit);
        /* Zero edges leave the destination unchanged. The projection
         * reads that stack word even though its result is discarded. */
        __asm__("" : "=m"(unit));
        origin[0] = r->x + r->points[previous].dx;
        origin[1] = r->y + r->points[previous].dy;
        origin[2] = 0;
        project_x_from_y(origin, unit, position[1]);
        c->floor_y = 0x7FBC00;
        return 1;
    }
    if (c->action >= 0x200 && c->action < 0x300 && c->action != 0x202)
        return 0;
    if (c->action != 0x30A && (r->flags & 0x8000))
        return 0;

    {
        register int dx __asm__("$2");
        register int prior_x __asm__("$5");
        dx = r->points[i].dx;
        prior_x = r->points[previous].dx;
        v[0] = dx - prior_x;
        v[1] = r->points[i].dy - r->points[previous].dy;
        v[2] = 0;
    }
    vector_normalize_q12_word(v, axis);
    __asm__("" : "=m"(axis));
    /* Normal and motion copies are dead stores in stock. The crossing
     * test uses raw coordinate deltas even after normalization. */
    normal[0] = 0U - axis[1];
    normal[1] = axis[0];
    axis[0] = 0;
    axis[1] = 0x1000;
    axis[2] = 0;
    v[0] = (int)((u32)actor->x - actor->previous_x) >> 8;
    v[1] = (int)((u32)actor->y - actor->previous_y) >> 8;
    v[2] = 0;
    motion[0] = v[0];
    motion[1] = v[1];
    motion[2] = 0;
    vector_normalize_q12_word(v, unit);
    unit[0] = v[0];
    unit[1] = v[1];
    unit[2] = v[2];

    /* Attachment X uses point 1 of the working copy, including on
     * records with more than two points. Keep the low product word. */
    if ((actor->y >> 8) > moving_record_starts[index].y + moving_record_starts[index].points[1].dy)
        rope_x = moving_record_starts[index].x + moving_record_starts[index].points[1].dx;
    else {
        register int product __asm__("$2");
        offset = (actor->y >> 8) - moving_record_starts[index].y;
        product = (u32)offset * LOOKUP()->rope_direction_x;
        rope_x = (product >> 17) + moving_record_starts[index].x;
    }

    if ((int)(0U - unit[0]) <= 0 &&
        ((LAST_X <= rope_x && X >= rope_x && !(r->flags & 0x8000)) || NEAR)) {
        rope = LOOKUP();
        if (rope->rope_partner)
            rope->rope_partner->rope_partner = 0;
        rope->field69C = 0;
        c->field69C = 0;
        c->rope_partner = rope;
        rope->rope_partner = c;
    } else if (unit[0] <= 0 &&
        ((LAST_X >= rope_x && X <= rope_x && !(r->flags & 0x8000)) || NEAR)) {
        rope = LOOKUP();
        if (rope->rope_partner)
            rope->rope_partner->rope_partner = 0;
        c->rope_partner = rope;
        rope->rope_partner = c;
        rope->field69C = 0;
        c->field69C = 0;
    } else {
        goto missed;
    }
    rope->rope_sway = (int)actor->velocity_x >> 4;
    rope->rope_grip_x = rope_x;
    bounds = actor->bounds;
    height = (actor->y >> 8) - 24;
    height -= bounds->size.pair.height;
    rope->rope_grip_y = height;
    height -= (moving_records[index].y + moving_records[index].points[0].dy);
    height += 24;
    /* Reuse previous for Y relative to the first point. Splitting
     * the two lifetimes changes the register chosen for rope_x. */
    previous = height + bounds->size.pair.height;
    rope->rope_distance = previous;
    rope->previous_rope_distance = previous;
    rope->rope_direction_x = 0;
    rope->rope_direction_y = 0x1000;
    actor->x = actor->previous_x = (u32)rope_x << 8;
    actor->acceleration_y = 0;
    actor->velocity_x = 0;
    actor->velocity_y = 0;
    actor->draw_priority = 0;
    c->rope_attached = 1;
    c->floor_y = actor->y;
    install_action(c, player_catch_floor_end_process);
    return 1;
missed:
    return 0;
}
