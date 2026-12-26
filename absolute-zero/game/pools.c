#include "pools.h"

/* fighter_lifecycle.c and controller.c initialize 80 and 65 records.
 * Double each at most once. Both resulting lists stay below the 256
 * traversal guards. No change to class, targeting or resource limits. */
void pool_request(Machine *s, ExtraPools *extra, PoolKind kind)
{
    static const struct {
        Word head, stride, count;
    } layout[POOL_KINDS] = {
        [ACTOR_POOL] = {0x802d0e34, 0x118, 80},
        [CONTROLLER_POOL] = {0x80111dc8, 0x720, 65}
    };
    const Word head = layout[kind].head, size = layout[kind].stride, count = layout[kind].count;
    if (word_at(s, head)) return;
    PoolStorage *p = &extra->pool[kind];
    if (p->linked) machine_fail(s, "native pool exhausted", head);

    /* Topology changes only at an extension boundary. Never let a
     * speculative lifted call allocate outside its rollback journal. */
    if (!p->base) {
        if (s->lift.shadow) machine_fail(s, "pool growth inside comparison", head);
        Region *r = kind == ACTOR_POOL ? region_new(&s->regions, count * size)
                                        : region_stacks(&s->regions, count * size);
        if (!r) machine_fail(s, "native pool allocation", head);
        p->base = r->base;
    } else {
        /* The original reset detached this list. Do not clear individual
         * recycled records here. Their prior stack contents are observable. */
        Word bytes = count * size * (kind == ACTOR_POOL ? 1u : 2u);
        memset(span_out(s, p->base, bytes), 0, bytes);
    }
    for (Word i = 0; i + 1 < count; ++i) put32(s, p->base + i * size, p->base + (i + 1) * size);
    put32(s, head, p->base);
    p->linked = true;
}
