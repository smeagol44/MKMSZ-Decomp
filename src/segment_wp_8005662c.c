#include "triples.h"

void particle_step_uppercut_bounce(ParticleNode *v, ParticleEmitter *s)
{
    motion_step_three_components(v, s);
    if ((short)v->position[1] >> 3 > (int)((u32)s->bounce_y - s->y)) {
        v->velocity[1] = -((short)v->velocity[1] >> 1);
        v->position[1] = ((u32)s->bounce_y - s->y) << 3;
    }
}
