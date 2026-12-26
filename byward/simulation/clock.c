#include <byward/clock.h>
#include <string.h>

void clock_open(Clock *c, unsigned hz)
{
    memset(c, 0, sizeof *c);
    c->hz = hz;
}

/* Count whole ticks without rounding their duration or multiplying a full
   uptime by the rate. The fractional part fits in one second of scaled units. */
uint64_t clock_ticks(const Clock *c, uint64_t ns)
{
    return ns / SECOND_NS * c->hz + ns % SECOND_NS * c->hz / SECOND_NS;
}

uint64_t clock_ns(const Clock *c, uint64_t ticks)
{
    return (ticks * SECOND_NS + c->hz - 1) / c->hz;
}

double clock_phase(const Clock *c, uint64_t ns)
{
    return (double)(ns % SECOND_NS * c->hz % SECOND_NS) / SECOND_NS;
}

bool clock_input(Clock *c, Input event)
{
    if (c->count == CLOCK_QUEUE || (unsigned)event.source >= SOURCES || (event.action & (event.action - 1u)))
        return false;
    /* Stable time order, including events from different devices. An OS
       event for a completed tick goes to the next tick. Never rewind. */
    if (clock_ticks(c, event.ns) < c->tick) ++c->late;
    unsigned i = c->count++;
    while (i && c->queue[i - 1].ns > event.ns) {
        c->queue[i] = c->queue[i - 1];
        --i;
    }
    c->queue[i] = event;
    return true;
}

unsigned clock_latch(Clock *c, unsigned *pressed, void (*press)(void *context, unsigned action), void *context)
{
    *pressed = 0;
    c->released = 0;
    unsigned n = 0;
    while (n < c->count && clock_ticks(c, c->queue[n].ns) <= c->tick) {
        const Input *e = &c->queue[n++];
        unsigned *held = &c->held[e->source];
        if (!e->action || !e->down) {
            unsigned before = *held;
            *held &= e->action ? ~e->action : 0;
            c->released |= before & ~(c->held[KEYS] | c->held[PAD] | c->held[STICK]);
        } else if (!(*held & e->action)) {
            *held |= e->action;
            *pressed |= e->action;
            if (press) press(context, e->action);
        }
    }
    if (n) {
        c->count -= n;
        c->consumed += n;
        memmove(c->queue, c->queue + n, c->count * sizeof(Input));
    }
    return c->held[KEYS] | c->held[PAD] | c->held[STICK];
}
