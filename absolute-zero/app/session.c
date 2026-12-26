#include "session.h"
#include <stddef.h>

void session_open(Session *s)
{
    *s = (Session){0};
    clock_open(&s->clock, TICK_HZ);
    clock_open(&s->second, TICK_HZ);
    s->digest = UINT32_C(2166136261);
}

bool session_reach(Session *s, uint64_t now, uint64_t *target)
{
    if (now < s->now) return false;
    s->now = now;
    *target = clock_ticks(&s->clock, now);
    return true;
}

unsigned session_input(Session *s, unsigned *pressed)
{
    return clock_latch(&s->clock, pressed, NULL, NULL);
}

View session_view(const Session *s)
{
    View v = {0};
    v.tick = s->epoch + s->clock.tick;
    v.alpha = clock_phase(&s->clock, s->now);
    return v;
}
