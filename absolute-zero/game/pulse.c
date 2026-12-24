#include "pulse.h"

static int ticks(int16_t length)
{
    const uint16_t wait = (uint16_t)length;
    return wait ? wait : 1;
}

static void begin(Pulse *p)
{
    p->on = p->running = p->rhythm.duration > 0;
    p->wait = ticks(p->rhythm.on);
}

void pulse_start(Pulse *p, const Rhythm *r)
{
    if (p->running && r->priority < p->rhythm.priority) return;
    *p = (Pulse){.rhythm = *r};
    begin(p);
}

void pulse_step(Pulse *p)
{
    Rhythm *r = &p->rhythm;
    if (!p->running || --p->wait > 0) return;
    if (p->on) {
        r->duration = (int16_t)(r->duration - r->on);
        if (++p->on_count >= r->on_interval) {
            p->on_count = 0;
            r->on = (int16_t)(r->on + r->on_step);
        }
        p->on = false;
        p->wait = ticks(r->off);
    } else {
        r->duration = (int16_t)(r->duration - r->off);
        if (++p->off_count >= r->off_interval) {
            p->off_count = 0;
            r->off = (int16_t)(r->off + r->off_step);
        }
        begin(p);
    }
}
