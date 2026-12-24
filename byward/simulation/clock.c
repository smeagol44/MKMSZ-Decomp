#include "simulation.h"
#include <string.h>

/* Count whole ticks without rounding their duration or multiplying a full
   uptime by 30. The fractional part fits in one second of scaled units. */
uint64_t complete_ticks(uint64_t ns)
{
    return ns / SECOND_NS * TICK_HZ + ns % SECOND_NS * TICK_HZ / SECOND_NS;
}

void sim_init(Simulation *s)
{
    memset(s, 0, sizeof *s);
    s->digest = UINT32_C(2166136261);
}

bool sim_input(Simulation *s, Input event)
{
    if (s->count == QUEUE_SIZE || (unsigned)event.source >= SOURCES ||
        event.action > INVENTORY_BUTTON || (event.action & (event.action - 1u)))
        return false;
    /* Stable time order, including events from different devices. An OS
       event for a completed tick goes to the next tick. Never rewind. */
    if (complete_ticks(event.ns) < s->tick)
        ++s->late;
    unsigned i = s->count++;
    while (i && s->queue[i-1].ns > event.ns) {
        s->queue[i] = s->queue[i-1];
        --i;
    }
    s->queue[i] = event;
    return true;
}

static void latch(Simulation *s, const Input *e)
{
    unsigned *held = &s->held[e->source];
    if (!e->action) {
        *held = 0;
    } else if (!e->down) {
        *held &= ~e->action;
    } else if (!(*held & e->action)) {
        *held |= e->action;
        if (e->action == WARP) {
            s->current.x = s->current.x < 0 ? 224 : -224;
            s->current.y = 0;
            s->current.cut = true;
        }
        if (e->action == PULSE)
            ++s->current.flashes;
    }
}

static int bounded(int v, int extent)
{
    return v < -extent ? -extent : v > extent ? extent : v;
}

static void mix(Simulation *s, uint32_t word)
{
    /* A trace fingerprint. No padding, native byte order or presentation state. */
    s->digest = (s->digest ^ word) * UINT32_C(16777619);
}

/* The player and Night Signal share timestamp ordering and device holds.
 * Only Night Signal runs the synthetic integrator below. */
unsigned latch_inputs(Simulation *s, unsigned *pressed)
{
    *pressed = 0;
    unsigned n = 0;
    while (n < s->count && complete_ticks(s->queue[n].ns) <= s->tick) {
        const Input *event = &s->queue[n++];
        if (event->down && !(s->held[event->source] & event->action))
            *pressed |= event->action;
        latch(s, event);
    }
    if (n) {
        s->count -= n;
        s->consumed += n;
        memmove(s->queue, s->queue + n, s->count * sizeof(Input));
    }
    return s->held[KEYS] | s->held[PAD] | s->held[STICK];
}

static void step(Simulation *s)
{
    State *p = &s->current;
    s->previous = *p;
    p->cut = false;
    unsigned pressed;
    p->held = latch_inputs(s, &pressed);
    for (unsigned i = 0; i < SOURCES; ++i) mix(s, s->held[i]);
    p->x = bounded(p->x + STEP * (!!(p->held & RIGHTWARD) - !!(p->held & LEFTWARD)), 295);
    p->y = bounded(p->y + STEP * (!!(p->held & DOWNWARD) - !!(p->held & UPWARD)), 115);
    ++s->tick;
    mix(s, (uint32_t)s->tick);
    mix(s, (uint32_t)s->consumed);
    mix(s, (uint32_t)p->x);
    mix(s, (uint32_t)p->y);
    mix(s, p->flashes);
    mix(s, p->cut);
}

bool sim_advance(Simulation *s, uint64_t now)
{
    if (now < s->now)
        return false;
    s->now = now;
    uint64_t target = complete_ticks(now);
    while (s->tick < target)
        step(s);
    return true;
}

View sim_view(const Simulation *s, bool interpolate)
{
    const State *p = &s->current, *q = &s->previous;
    double alpha = (double)(s->now % SECOND_NS * TICK_HZ % SECOND_NS) / SECOND_NS;
    double f = interpolate && !p->cut ? alpha : 1.0;
    View v = {s->tick, alpha, q->x + (p->x - q->x) * f, q->y + (p->y - q->y) * f,
              s->tick ? (s->tick - 1 + (interpolate ? alpha : 1.0)) / TICK_HZ : 0.0,
              p->held, p->flashes, p->cut};
    return v;
}
