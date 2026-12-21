#ifndef MKMSZ_TRIPLES_H
#define MKMSZ_TRIPLES_H

#include "actors.h"

/* 80039564 links the particle pool at +28. Position, velocity and age
 * are raw halfwords. Tests and projections interpret them as signed. */
typedef struct ParticleNode {
    short base[3], pad6;
    u16 position[3], padE;
    u16 velocity[3], pad16;
    short acceleration[3], pad1E;
    u16 ticks, frame;
    byte pad24[4];
    struct ParticleNode *next;
} ParticleNode;

/* Controller argument +6F4 points at this record. A repeated process
 * using the same record sees the same countdown and pool addresses. */
typedef struct ParticleEmitter {
    ParticleNode *pool;
    byte *vertices, *colors;
    int palette;
    int *frames; /* count followed by texture IDs */
    u32 color_tag_selector;
    short limits[3], bounce_y, values[4], mode[3];
    byte pad2E[2];
    int countdown, lifetime, delay, attempts, spread;
    u32 threshold;
    int capacity;
    int x, y, z;
    short key_count;
    byte rgb[4][4];
    short extent[4], pad72;
    int (*expired)(ParticleNode *, struct ParticleEmitter *);
    void (*step)(ParticleNode *, struct ParticleEmitter *);
    void (*initialize)(ParticleNode *, struct ParticleEmitter *);
} ParticleEmitter;

typedef char check_particle_size[sizeof(ParticleNode) == 0x2C ? 1 : -1];
typedef char check_emitter_size[sizeof(ParticleEmitter) == 0x80 ? 1 : -1];

extern void motion_step_three_components(ParticleNode *, ParticleEmitter *);
extern void particle_set_acceleration(ParticleNode *, ParticleEmitter *);

#endif
