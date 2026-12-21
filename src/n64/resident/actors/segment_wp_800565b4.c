#include "triples.h"

extern int random_uniform(unsigned int n);
extern int random_spread(int limit);

void particle_init_uppercut(ParticleNode *p, ParticleEmitter *spec)
{
    p->velocity[0] = random_spread(spec->limits[0]);
    p->velocity[1] = -random_uniform(spec->limits[1]) - 0x22;
    p->velocity[2] = random_spread(spec->limits[2]);
    p->acceleration[0] = 0;
    p->acceleration[1] = spec->values[1];
    p->acceleration[2] = 0;
}
