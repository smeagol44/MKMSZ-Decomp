#ifndef AZ_STAGE_DIGEST_H
#define AZ_STAGE_DIGEST_H
#include "stage.h"

/* Same ordered scalar stream as tests/temple_run.py, independent of layout. */
static inline uint32_t stage_digest(uint32_t h, const StageState *v)
{
    const int values[] = {(int)v->step,     v->selector,   v->lock,          v->gates,      v->finish,
                          v->lives,         v->stage,      v->player.action, v->player.x,   v->player.y,
                          v->player.health, v->columns[0], v->columns[1],    v->columns[2], v->columns[3]};
    for (unsigned i = 0; i < sizeof values / sizeof values[0]; i++)
        h = (h ^ (uint32_t)values[i]) * 16777619u;
    for (int i = 0; i < v->enemy_count; i++) {
        FighterState e = v->enemies[i];
        const int enemy[] = {e.slot, e.kind, e.x, e.y, e.health, e.action};
        for (unsigned j = 0; j < sizeof enemy / sizeof enemy[0]; j++)
            h = (h ^ (uint32_t)enemy[j]) * 16777619u;
    }
    return h;
}

#endif
