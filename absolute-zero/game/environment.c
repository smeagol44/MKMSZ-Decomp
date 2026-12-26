#include "environment.h"
#include <stdlib.h>

static void contact(Mechanism *m, const Body *b, int x, int radius, unsigned side, Contacts *out)
{
    unsigned bit = 1u << side;
    if (!b->live || b->left > x + radius || b->right < x - radius) return;
    if (abs(b->x - x) < radius && !(m->killed & bit)) {
        if (m->hit & bit) out->repeat |= bit;
        out->crush |= bit;
        m->killed |= bit;
    } else if (!(m->hit & bit)) out->graze |= bit;
    else return;
    m->hit |= bit;
    out->source[side] = x;
}

/* temple_run_crushing_column. The original waits count fields. At 30 Hz
 * wait(10) gives five ticks, wait(1) and wait(2) each give one. */
void column_tick(Mechanism *m, const Body body[2], int x, unsigned delay, unsigned bit, Contacts *out)
{
    enum { WATCH, DROP, LOW, LIFT };
    if (m->wait && --m->wait) return;
    switch (m->phase) {
    case WATCH:
        for (int i = 0; i < 2; i++) {
            const Body *b = &body[i];
            if (b->live && abs(b->y) < 4 && abs(x - (b->x < x ? b->right : b->left)) <= 100) {
                m->wait = 5;
                m->phase = DROP;
                m->hit = m->killed = 0;
            }
        }
        break;
    case DROP:
        /* The six cumulative displacements are 16,48,96,160,240,336. */
        m->speed += 16;
        m->y += m->speed;
        if (m->y >= 0) {
            m->y = m->speed = 0;
            m->phase = LOW;
            m->wait = delay;
            out->strike |= bit;
        }
        for (unsigned i = 0; i < 2; i++)
            if (m->y >= body[i].top && m->y - 451 <= body[i].bottom)
                contact(m, &body[i], x, 100, i, out);
        break;
    case LOW:
        out->retract |= bit;
        m->phase = LIFT;
        break;
    case LIFT:
        for (int i = 0; !m->y && i < 2; i++)
            if (body[i].live && body[i].y >= 0 && body[i].right > x-100 && body[i].left < x+100) return;
        m->y -= 8;
        if (m->y <= COLUMN_UP) {
            m->y = COLUMN_UP;
            m->phase = WATCH;
        }
        break;
    }
}

/* prison_run_crusher. The rotating head contacts on source frame 16.
 * Scheduling varies the idle interval only, never the animation rate. */
void hammer_tick(Mechanism *m, const Body body[2], int x, unsigned delay, unsigned bit, Contacts *out)
{
    if (m->wait && --m->wait) return;
    if (++m->phase == HAMMER_HIT) {
        out->strike |= bit;
        for (unsigned i = 0; i < 2; i++)
            if (body[i].y >= -191) contact(m, &body[i], x, 76, i, out);
    }
    if (m->phase == HAMMER_LAST) {
        m->wait = delay;
        m->hit = m->killed = 0;
    } else if (m->phase > HAMMER_LAST) m->phase = 1;
}

void abyss_tick(Environment *e, const Body body[2], Contacts *out)
{
    for (unsigned i = 0; i < 2; i++) {
        const Body *b = body + i;
        unsigned bit = 1u << i;
        if (!b->live || b->held || b->y < FALL_COMMITTED) continue;
        if (!(e->plunging & bit)) out->scream |= bit;
        e->plunging |= bit;
        if (b->y >= FALL_LIMIT) out->lost |= bit;
    }
    e->plunging &= ~out->lost;
}
