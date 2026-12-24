#include "night_signal.h"

static int bounded(int v, int extent)
{
    return v < -extent ? -extent : v > extent ? extent : v;
}

static void mix(Session *s, uint32_t word)
{
    /* A trace fingerprint. No padding, native byte order or presentation state. */
    s->digest = (s->digest ^ word) * UINT32_C(16777619);
}

static void press(void *context, unsigned action)
{
    Beacon *b = context;
    if (action == WARP) {
        b->x = b->x < 0 ? 224 : -224;
        b->y = 0;
        b->cut = true;
    }
    if (action == PULSE) ++b->flashes;
}

static void step(NightSignal *n, Session *s)
{
    Beacon *p = &n->current;
    Clock *c = &s->clock;
    n->previous = *p;
    p->cut = false;
    unsigned pressed;
    p->held = clock_latch(c, &pressed, press, p);
    for (unsigned i = 0; i < SOURCES; ++i) mix(s, c->held[i]);
    p->x = bounded(p->x + NIGHT_STEP * (!!(p->held & RIGHTWARD) - !!(p->held & LEFTWARD)), 295);
    p->y = bounded(p->y + NIGHT_STEP * (!!(p->held & DOWNWARD) - !!(p->held & UPWARD)), 115);
    ++c->tick;
    mix(s, (uint32_t)c->tick);
    mix(s, (uint32_t)c->consumed);
    mix(s, (uint32_t)p->x);
    mix(s, (uint32_t)p->y);
    mix(s, p->flashes);
    mix(s, p->cut);
}

bool night_advance(NightSignal *n, Session *s, uint64_t now)
{
    uint64_t target;
    if (!session_reach(s, now, &target)) return false;
    while (s->clock.tick < target)
        step(n, s);
    return true;
}

View night_view(const NightSignal *n, const Session *s, bool interpolate)
{
    const Beacon *p = &n->current, *q = &n->previous;
    View v = session_view(s);
    double f = interpolate && !p->cut ? v.alpha : 1.0;
    v.x = q->x + (p->x - q->x) * f;
    v.y = q->y + (p->y - q->y) * f;
    v.time = v.tick ? (v.tick - 1 + (interpolate ? v.alpha : 1.0)) / TICK_HZ : 0.0;
    v.held = p->held;
    v.flashes = p->flashes;
    v.cut = p->cut;
    return v;
}
