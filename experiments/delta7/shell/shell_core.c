#include "shell_core.h"

static uint32_t fnv(uint32_t h, const void *p, int n)
{
    const unsigned char *b = p;
    while (n--) { h ^= *b++; h *= 16777619u; }
    return h;
}

void shell_init(ShellCore *c)
{
    ShellState s = {0, 120, 0, 0, 0, 0};
    c->prev = c->cur = s;
    c->ticks = 0; c->dropped_units = 0; c->head = c->tail = 0; c->overflow = 0;
    c->digest = 2166136261u;
}

int shell_push(ShellCore *c, ShellInput in)
{
    int next = (c->tail + 1) % SHELL_QUEUE;
    if (next == c->head) { c->overflow++; return 0; }
    c->queue[c->tail] = in;
    c->tail = next;
    return 1;
}

static void step(ShellCore *c)
{
    int64_t end = (c->ticks + 1) * SHELL_TICK_UNITS;
    ShellState s = c->cur;
    /* Latch every input whose timestamp falls before this tick's end. */
    while (c->head != c->tail && c->queue[c->head].t_ns * 30 < end) {
        ShellInput in = c->queue[c->head];
        c->head = (c->head + 1) % SHELL_QUEUE;
        if (in.button == 0 && in.down && !s.held) { s.vx = -s.vx; s.pose ^= 1; }   /* edge: turn */
        if (in.button == 0) s.held = in.down;
        if (in.button == 1 && in.down) { s.x = 0; s.cut++; }                        /* teleport: a cut */
    }
    s.x += s.vx;
    if (s.x > 6000) { s.x = 12000 - s.x; s.vx = -s.vx; }
    if (s.x < -6000) { s.x = -12000 - s.x; s.vx = -s.vx; }
    s.tick = (uint32_t)(c->ticks + 1);
    c->prev = c->cur;
    c->cur = s;
    c->ticks++;
    unsigned char rec[14] = {(unsigned char)(s.x >> 24), (unsigned char)(s.x >> 16), (unsigned char)(s.x >> 8), (unsigned char)s.x,
                             (unsigned char)(s.vx >> 24), (unsigned char)(s.vx >> 16), (unsigned char)(s.vx >> 8), (unsigned char)s.vx,
                             s.pose, s.held, (unsigned char)(s.cut >> 8), (unsigned char)s.cut, (unsigned char)(s.tick >> 8), (unsigned char)s.tick};
    c->digest = fnv(c->digest, rec, (int)sizeof rec);
}

int shell_advance(ShellCore *c, int64_t now_ns)
{
    int64_t units = now_ns * 30 - c->dropped_units;
    int ran = 0;
    while ((c->ticks + 1) * SHELL_TICK_UNITS <= units) {
        if (ran == SHELL_MAX_TICKS_PER_FRAME) {               /* drop the rest; count it */
            c->dropped_units += units - c->ticks * SHELL_TICK_UNITS;
            break;
        }
        step(c);
        ran++;
    }
    return ran;
}

ShellDrawn shell_present(const ShellCore *c, int64_t now_ns, int interpolate)
{
    ShellDrawn d;
    int64_t alpha = now_ns * 30 - c->dropped_units - c->ticks * SHELL_TICK_UNITS;
    if (alpha < 0) alpha = 0;
    if (alpha >= SHELL_TICK_UNITS) alpha = SHELL_TICK_UNITS - 1;
    d.pose = c->cur.pose;
    d.cut = c->cur.cut;
    if (!interpolate || c->cur.cut != c->prev.cut)            /* never blend across a cut */
        d.x_e9 = (int64_t)c->cur.x * SHELL_TICK_UNITS;
    else
        d.x_e9 = (int64_t)c->prev.x * SHELL_TICK_UNITS + (int64_t)(c->cur.x - c->prev.x) * alpha;
    return d;
}
