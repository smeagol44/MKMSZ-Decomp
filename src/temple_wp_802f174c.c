#include "triples.h"
extern int func_80015F80(unsigned int n);
extern int func_80015FD8(int limit);

#define ABS(x) ((x) < 0 ? -(x) : (x))
void temple_init_directed_particle(ParticleNode *d, ParticleEmitter *s)
{
    int v;
    v = s->limits[0];
    if (v >= 0) v = func_80015F80(v); else v = func_80015F80(-v);
    v += 50;
    d->velocity[0] = s->limits[0] > 0 ? v : (s->limits[0] >= 0 ? 0 : -v);
    d->velocity[1] = func_80015FD8(s->limits[1]);
    d->velocity[2] = func_80015FD8(s->limits[2]);
    v = func_80015F80(ABS(s->values[0]));
    d->acceleration[0] = s->values[0] > 0 ? v : (s->values[0] >= 0 ? 0 : -v);
    d->acceleration[1] = s->values[1];
    d->acceleration[2] = s->values[2];
}
