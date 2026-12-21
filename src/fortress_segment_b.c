#include "action_calls.h"
#include "triples.h"
extern int func_80015F80(unsigned int);
extern int func_80015FD8(int limit);

void fortress_init_rising_particle(ParticleNode *out, ParticleEmitter *spec)
{
    out->velocity[0] = 0;
    out->velocity[1] = (short) -func_80015F80((int) spec->limits[1]);
    out->velocity[2] = 0;
    out->acceleration[0] = 0;
    out->acceleration[1] = 0;
    out->acceleration[2] = 0;
    out->position[0] = (u16) (out->position[0] + func_80015FD8(0x1E0));
    out->position[2] = (u16) (out->position[2] + func_80015FD8(0x1E0));
}
