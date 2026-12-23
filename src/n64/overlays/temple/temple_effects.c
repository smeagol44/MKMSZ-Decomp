#include "triples.h"

extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
#define ABS(x) ((x) < 0 ? -(x) : (x))

void temple_init_directed_particle(ParticleNode *d, ParticleEmitter *s)
{
    int v;
    v = s->limits[0];
    if (v >= 0) v = random_uniform(v); else v = random_uniform(-v);
    v += 50;
    d->velocity[0] = s->limits[0] > 0 ? v : (s->limits[0] >= 0 ? 0 : -v);
    d->velocity[1] = random_spread(s->limits[1]);
    d->velocity[2] = random_spread(s->limits[2]);
    v = random_uniform(ABS(s->values[0]));
    d->acceleration[0] = s->values[0] > 0 ? v : (s->values[0] >= 0 ? 0 : -v);
    d->acceleration[1] = s->values[1];
    d->acceleration[2] = s->values[2];
}
