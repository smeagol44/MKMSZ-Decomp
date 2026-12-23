#include "action_calls.h"

extern int field_800C11A0;
extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
extern Actor *actor_alloc(void);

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
    c->floor_y = field_800C11A0 + 0xD800u;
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
