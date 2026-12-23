/* Per-frame motion of single particles. */
#include "action_calls.h"
#include "triples.h"
#include "scene_trigger.h"
#include "animation_frames.h"
#include "actors.h"

extern int debris_floor_y;
extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
extern Actor *actor_alloc(void);
extern int angle_sine_q12(int a);
extern int angle_cosine_q12_alt(int a);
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

/* No active dispatch slot identified. Only the signed +0A test is
 * established. The display units and the role of this cutoff are open. */
int func_8003A2E4(const short *record)
{
    return record[5] < -0x730;
}

int particle_lifetime_expired(ParticleNode *out, ParticleEmitter *spec)
{
    return spec->lifetime < (short)out->ticks;
}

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

void particle_step_half_rate_frame(ParticleNode *out, ParticleEmitter *unused)
{
    u16 old = out->ticks++;
    if (old & 1) out->frame++;
    out->velocity[0] += out->acceleration[0];
    out->velocity[1] += out->acceleration[1];
    out->velocity[2] += out->acceleration[2];
    out->position[0] += out->velocity[0];
    out->position[1] += out->velocity[1];
    out->position[2] += out->velocity[2];
}

void particle_step_spread_bounce(ParticleNode *out, ParticleEmitter *spec)
{
    out->velocity[0] += out->acceleration[0];
    out->velocity[1] += out->acceleration[1];
    out->velocity[2] += out->acceleration[2];
    out->ticks++;
    out->position[0] += out->velocity[0];
    out->position[1] += out->velocity[1];
    out->position[2] += out->velocity[2];
    if ((spec->spread >> 1) < (short)out->position[1]) {
        out->velocity[1] = -((u16)spec->values[1] * 8);
        out->position[1] = spec->spread >> 1;
    }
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

/* Both burst producers store their own address in the successor's
 * argument slot. A running child expects this parent and its source
 * actor to remain live until the last copy. */
void burst_particle(void)
{
    Controller *c = g_current_controller;
    int x, y, z, velocity_x, velocity_y, i;
    Controller *parent;
    Actor *source, *particle;

    x = c->args[6];
    c->floor_y = debris_floor_y + 0xD800u;
    y = c->args[7];
    z = c->args[2];
    parent = (Controller *)c->arg0;
    velocity_y = 0x40000 - random_uniform(0xE0000);
    velocity_x = random_spread(0x40000);
    source = g_current_controller->actor;
    particle = actor_alloc();
    /* Stock exits without decrementing the parent's outstanding count. */
    if (!particle)
        controller_exit_current();
    __builtin_memcpy((byte *)particle + 4, (byte *)source + 4, sizeof(Actor) - 4);
    actor_list_insert(particle, &active_actors);
    particle->velocity_x = velocity_x;
    particle->velocity_y = velocity_y;
    particle->x = x;
    particle->y = y;
    particle->z = z;
    for (i = 0; i < 16; i++) {
        /* Refresh just +60..+9F. The positions and velocities stay local. */
        __builtin_memcpy((byte *)particle + 0x60, (byte *)source + 0x60, 0x40);
        particle->velocity_y += 0x8000;
        particle->frame_pending = 0;
        particle->flags &= ~0x20;
        controller_wait(3);
    }
    actor_list_remove(particle, &active_actors);
    parent->field680--;
    controller_exit_current();
}
