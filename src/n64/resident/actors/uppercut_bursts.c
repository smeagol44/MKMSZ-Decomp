#include "triples.h"
#include "action_calls.h"

extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
extern short field_800A1614;

void particle_init_uppercut(ParticleNode *p, ParticleEmitter *spec)
{
    p->velocity[0] = random_spread(spec->limits[0]);
    p->velocity[1] = -random_uniform(spec->limits[1]) - 0x22;
    p->velocity[2] = random_spread(spec->limits[2]);
    p->acceleration[0] = 0;
    p->acceleration[1] = spec->values[1];
    p->acceleration[2] = 0;
}

void particle_step_uppercut_bounce(ParticleNode *v, ParticleEmitter *s)
{
    motion_step_three_components(v, s);
    if ((short)v->position[1] >> 3 > (int)((u32)s->bounce_y - s->y)) {
        v->velocity[1] = -((short)v->velocity[1] >> 1);
        v->position[1] = ((u32)s->bounce_y - s->y) << 3;
    }
}

/* The second burst samples the render bit before this process clears it. */
void launch_uppercut_bursts(void)
{
    Controller *c = g_current_controller;
    Actor *actor = c->actor;
    int x;
    c->args[3] = 5;
    c->args[2] = actor->z;
    field_800A1614 = 0;
    if (actor->render & 0x10) {
        x = actor->x - 0x5000;
        c->records = (struct Pickup *)x;
        c->arg0 = x;
    } else {
        x = actor->x + 0x3200;
        c->records = (struct Pickup *)x;
        c->arg0 = x;
    }
    g_current_controller->args[0] = g_current_controller->args[1] = actor->y + 0x5000;
    controller_clone_alloc(0x15, spawn_contact_burst);
    controller_wait(2);
    field_800A1614 = 0x10;
    controller_clone_alloc(0x15, spawn_contact_burst);
    controller_wait(2);
    field_800A1614 = 0;
    controller_exit_current();
}
