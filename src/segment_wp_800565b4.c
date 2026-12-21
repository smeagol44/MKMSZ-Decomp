#include "triples.h"

extern int func_80015F80(unsigned int n);
extern int func_80015FD8(int limit);

void particle_init_uppercut(ParticleNode *p, ParticleEmitter *spec)
{
    p->velocity[0] = func_80015FD8(spec->limits[0]);
    p->velocity[1] = -func_80015F80(spec->limits[1]) - 0x22;
    p->velocity[2] = func_80015FD8(spec->limits[2]);
    p->acceleration[0] = 0;
    p->acceleration[1] = spec->values[1];
    p->acceleration[2] = 0;
}
