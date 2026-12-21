#include "triples.h"

extern int angle_sine_q12(int a);
extern int angle_cosine_q12_alt(int a);

/* The two Wind emitters use lifetime 46. Keep the phase based on the
 * pre-increment age and the unmodulated position in a separate triple. */
void particle_step_orbit(ParticleNode *p, ParticleEmitter *spec)
{
    short ticks = p->ticks++;
    int angle = (((int)((u32)ticks << 16) >> 4) / spec->lifetime) * 2;

    p->velocity[0] += p->acceleration[0];
    p->velocity[1] += p->acceleration[1];
    p->velocity[2] += p->acceleration[2];
    p->base[0] += (short)p->velocity[0];
    p->base[1] += (short)p->velocity[1];
    p->base[2] += (short)p->velocity[2];
    p->position[0] = p->base[0] + ((angle_cosine_q12_alt(angle) * spec->spread) >> 12);
    p->position[1] = p->base[1];
    p->position[2] = p->base[2] + ((angle_sine_q12(angle) * spec->spread) >> 12);
}
