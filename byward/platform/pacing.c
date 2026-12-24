#include <SDL3/SDL.h>
#include <byward/clock.h>
#include <byward/pacing.h>

void meter_add(Meter *m, uint64_t interval)
{
    if (!interval) return;
    m->intervals[m->cursor] = (float)interval / 1e6f;
    m->cursor = (m->cursor + 1) % METER_LENGTH;
    if (m->samples < METER_LENGTH) ++m->samples;
    float sum = 0;
    m->peak_ms = 0;
    for (unsigned i = 0; i < m->samples; ++i) {
        const float ms = m->intervals[i];
        sum += ms;
        if (ms > m->peak_ms) m->peak_ms = ms;
    }
    m->mean_ms = sum / (float)m->samples;
    m->fps = 1000 / m->mean_ms;
}

void pace_wait(Pace *p, unsigned cap)
{
    if (!cap) return;
    const uint64_t wall = SDL_GetTicksNS();
    /* The rebase keeps slot * SECOND_NS far from overflow. */
    if (p->cap != cap || wall - p->start > 3600 * SECOND_NS) *p = (Pace){wall, 0, cap};
    ++p->slot;
    const uint64_t deadline = p->start + p->slot * SECOND_NS / cap;
    if (deadline > wall) SDL_DelayPrecise(deadline - wall);
    else p->slot = (wall - p->start) * cap / SECOND_NS;
}
