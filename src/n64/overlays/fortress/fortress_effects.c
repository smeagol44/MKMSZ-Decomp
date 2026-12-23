#include "action_calls.h"
#include "triples.h"

extern int random_uniform(unsigned int);
extern int random_spread(int limit);

void fortress_init_rising_particle(ParticleNode *out, ParticleEmitter *spec)
{
    out->velocity[0] = 0;
    out->velocity[1] = (short) -random_uniform((int) spec->limits[1]);
    out->velocity[2] = 0;
    out->acceleration[0] = 0;
    out->acceleration[1] = 0;
    out->acceleration[2] = 0;
    out->position[0] = (u16) (out->position[0] + random_spread(0x1E0));
    out->position[2] = (u16) (out->position[2] + random_spread(0x1E0));
}
