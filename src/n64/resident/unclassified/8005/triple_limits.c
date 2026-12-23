#include "actors.h"
#include "triples.h"

extern int random_uniform(unsigned int);
extern int random_spread(int);

#define LIMIT(i) ((short)(spec->limits[i] & ~1))
#define MAG(i) (LIMIT(i) < 0 ? -LIMIT(i) : LIMIT(i))
#define ASSIGN_DELTA(i, source, target) { \
    if (source->limits[i] & 1) \
        target->velocity[0] = random_spread(MAG(i)); \
    else { \
        int sample = random_uniform(MAG(i)); \
        out->velocity[0] = spec->limits[i] > 0 ? sample : spec->limits[i] < 0 ? -sample : 0; \
    } \
}

void particle_set_deltas(ParticleNode *dest, ParticleEmitter *params)
{
    ParticleNode *out = dest;
    ParticleEmitter *spec = params;

    /* Both executables overwrite the first halfword three times.
     * Preserve all draws. The first test and odd store use the original
     * pointers while the others use the local copies. */
    ASSIGN_DELTA(0, params, dest);
    ASSIGN_DELTA(1, spec, out);
    ASSIGN_DELTA(2, spec, out);
    particle_set_acceleration(dest, params);
}
