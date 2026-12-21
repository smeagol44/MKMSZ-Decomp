#include "actors.h"
#include "triples.h"
extern int random_uniform(unsigned int);
extern int random_spread(int limit);

#define ABS(x) ((x) < 0 ? -(x) : (x))

void earth_init_directed_particle(ParticleNode *out, ParticleEmitter *spec)
{
    int r;
    r = spec->limits[0];
    if (r >= 0) r = random_uniform(r) + 50; else r = random_uniform(-r) + 50;
    out->velocity[0] = spec->limits[0] > 0 ? r : (spec->limits[0] < 0 ? -r : 0);
    out->velocity[1] = random_spread(spec->limits[1]);
    out->velocity[2] = random_spread(spec->limits[2]);
    r = random_uniform(ABS(spec->values[0]));
    out->acceleration[0] = spec->values[0] > 0 ? r : (spec->values[0] < 0 ? -r : 0);
    out->acceleration[1] = spec->values[1];
    out->acceleration[2] = spec->values[2];
}
