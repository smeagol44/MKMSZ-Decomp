#ifndef AZ_TEST_MOMENT_H
#define AZ_TEST_MOMENT_H
#include <byward/machine.h>
#include <stdio.h>
#include <stdlib.h>

/* All that a stage is, apart from what it reads. Threads on the host's stacks
 * aren't in it, so the original's own switches have to be in use. */
typedef struct {
    Registers cpu;
    Regions regions;
    unsigned step;
    Word bank;
    bool side;
    uint8_t *ram, *hooks, *state;
} Moment;

static bool keep(Moment *m, const Machine *s)
{
    if (s->threads || !regions_copy(&m->regions, &s->regions)) return false;
    if (!m->ram) {
        m->ram = malloc(RAM_SIZE);
        m->hooks = malloc(sizeof s->hooks);
        m->state = malloc(s->state_size);
    }
    if (!m->ram || !m->hooks || !m->state) return false;
    m->step = s->step;
    m->cpu = s->cpu;
    m->bank = s->bank;
    m->side = s->side;
    memcpy(m->ram, s->ram, RAM_SIZE);
    memcpy(m->hooks, s->hooks, sizeof s->hooks);
    memcpy(m->state, s->state, s->state_size);
    return true;
}

static void back_to(const Moment *m, Machine *s)
{
    if (!regions_copy(&s->regions, &m->regions)) {
        fputs("Cannot restore data regions\n", stderr);
        exit(1);
    }
    s->step = m->step;
    s->cpu = m->cpu;
    s->bank = m->bank;
    s->side = m->side;
    memcpy(s->ram, m->ram, RAM_SIZE);
    memcpy(s->hooks, m->hooks, sizeof s->hooks);
    memcpy(s->state, m->state, s->state_size);
}

static void forget(Moment *m)
{
    regions_clear(&m->regions);
    free(m->ram);
    free(m->hooks);
    free(m->state);
}
#endif
