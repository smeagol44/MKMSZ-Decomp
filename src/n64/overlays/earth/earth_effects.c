/* Earth: visual effects and particles. */
#include "action_calls.h"
#include "triples.h"
#include "restart.h"
#include "actors.h"

extern int random_spread(int limit);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern int random_uniform(unsigned int);
#define ABS(x) ((x) < 0 ? -(x) : (x))

void earth_init_particle_velocity(ParticleNode *out, ParticleEmitter *spec)
{
    out->velocity[0] = random_spread((int) spec->limits[0]);
    out->velocity[1] = random_spread((int) spec->limits[1]);
    out->velocity[2] = random_spread((int) spec->limits[2]);
    particle_set_acceleration(out, spec);
}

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

void earth_step_particle_bounce(ParticleNode *v, ParticleEmitter *s)
{
    motion_step_three_components(v, s);
    if ((short)v->position[1] >> 3 > (int)((u32)s->bounce_y - s->y)) {
        v->velocity[1] = -((short)v->velocity[1] >> 1);
        v->position[1] = ((u32)s->bounce_y - s->y) << 3;
    }
}

void earth_fade_actor_to_full(void)
{
    int i, j;
    int v;

    for (i = 0; i < 0x100; i += 5) {
        v = ((0x100 - (byte)i) * 0x80 + (byte)i * 0xFF) >> 8;
        for (j = 0; j < 4; j++)
            g_current_controller->actor->channels[0][j] = g_current_controller->actor->channels[1][j] =
                g_current_controller->actor->channels[2][j] = v;
        controller_wait(2);
    }
    controller_exit_current();
}
