#include "actors.h"
#include "triples.h"

extern int func_80015F80(unsigned int);
extern int func_80015FD8(int);

#define LIMIT(i) ((short)(spec->limits[i] & ~1))
#define MAG(i) (LIMIT(i) < 0 ? -LIMIT(i) : LIMIT(i))
#define ASSIGN_DELTA(i, source, target) { \
    if (source->limits[i] & 1) \
        target->velocity[0] = func_80015FD8(MAG(i)); \
    else { \
        int sample = func_80015F80(MAG(i)); \
        out->velocity[0] = spec->limits[i] > 0 ? sample : spec->limits[i] < 0 ? -sample : 0; \
    } \
}

void func_8005F54C(ParticleNode *dest, ParticleEmitter *params)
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
