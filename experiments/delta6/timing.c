/* Delta VI timing fixture: a fixed-rate simulation presented at independent
 * rates, with interpolation, discrete state and discontinuities.
 *
 * Simulation: 30 dispatches per second (Prism I's steady policy, extra = 2),
 * integer state only. Three synthetic objects:
 *   A  a mover with a velocity per dispatch that reflects at two walls;
 *   B  a waiter driven by Prism I's dispatcher rule (subtract extra + 1,
 *      wake at <= 0, s16 wrap). Controller 0 toggles a discrete pose and
 *      controller 2 teleports B half a screen (a discontinuity);
 *   C  a frame counter advanced by Prism I's rate timer.
 *
 * Time: wall time is an integer number of nanoseconds. The accumulator holds
 * nanoseconds x 30, so a dispatch is exactly 1e9 units and nothing drifts.
 * Input events carry sim timestamps and are latched on dispatches. A naive
 * variant latches them on presentation frames instead, for comparison.
 *
 * Presentation reads only two completed states (previous and current). It
 * interpolates positions and never across a teleport. The pose and the frame
 * counter are discrete and are drawn from the current state only.
 * Original fixtures only; nothing here models the game's renderer.
 */
#include "emit.h"

#define RATE 30u
#define UNIT 1000000000ull          /* one dispatch in accumulator units */
#define WALL (320 * 256)
#define MAXSTEP 8u                  /* dispatches per frame before time is dropped */
#define TICKS 300u                  /* ten seconds of simulation */

static int32_t s16(uint32_t v) { v &= 0xFFFFu; return (v & 0x8000u) ? (int32_t)v - 0x10000 : (int32_t)v; }

typedef struct {
    int32_t ax, avx, bx;
    uint32_t pose, frame, teleport, timer;
    int32_t wait[3];
    uint32_t tick;
} Sim;

static const int32_t reload[3] = { 4, 6, 13 };
static const uint64_t input_ns[4] = { 1234000000ull, 2500000000ull, 5000100000ull, 7770000000ull };

static void sim_init(Sim *s)
{
    memset(s, 0, sizeof *s);
    s->ax = 10 * 256; s->avx = 900; s->bx = 40 * 256; s->timer = 1;
    for (int i = 0; i < 3; i++) s->wait[i] = reload[i];
}

static void sim_tick(Sim *s, int inputs)
{
    s->tick++;
    s->avx += 64 * inputs;
    s->ax += s->avx;
    if (s->ax > WALL) { s->ax = 2 * WALL - s->ax; s->avx = -s->avx; }
    if (s->ax < 0) { s->ax = -s->ax; s->avx = -s->avx; }
    s->bx += 128;
    s->teleport = 0;
    for (int i = 0; i < 3; i++) {
        int32_t w = s16((uint32_t)s->wait[i] - (2 + 1));
        if (w <= 0) {
            s->wait[i] = reload[i];
            if (i == 0) s->pose ^= 1;
            if (i == 2) { s->bx = (s->bx + 160 * 256) % WALL; s->teleport = 1; }
        } else s->wait[i] = w;
    }
    s->timer = (s->timer - 1) & 0xFFFFu;
    if (s->timer == 0) { s->timer = 3; s->frame = (s->frame + 1) & 7; }
}

static uint32_t mix(uint32_t h, uint32_t v) { for (int i = 3; i >= 0; i--) { h ^= (v >> (i * 8)) & 0xFF; h *= 16777619u; } return h; }
static uint32_t state_hash(uint32_t h, const Sim *s)
{
    h = mix(h, (uint32_t)s->ax); h = mix(h, (uint32_t)s->avx); h = mix(h, (uint32_t)s->bx);
    h = mix(h, s->pose); h = mix(h, s->frame); h = mix(h, s->teleport);
    return h;
}

/* Interpolated coordinate between two completed states, alpha in 1/65536. */
static int32_t lerp(int32_t a, int32_t b, uint32_t alpha)
{
    int64_t d = (int64_t)b - a;
    return (int32_t)(a + (d * (int64_t)alpha) / 65536);
}

static uint32_t xs;
static uint32_t rnd(void) { xs ^= xs << 13; xs ^= xs >> 17; xs ^= xs << 5; return xs; }

typedef struct { uint32_t frames, ticks, dropped, trace, latch_trace, bounds, smear; uint32_t ticks_at_10s; } Run;

/* rate = 0 selects a jittered schedule (1..50 ms, one 500 ms hitch). */
static Run present(uint32_t rate, int interpolate_teleports)
{
    Run r; memset(&r, 0, sizeof r);
    Sim cur, prev, alt;                      /* alt: the frame-latched variant */
    sim_init(&cur); prev = cur; sim_init(&alt);
    uint32_t h = 2166136261u, ha = 2166136261u;
    uint64_t acc = 0, now = 0, last = 0;
    unsigned next_input = 0, alt_pending = 0, alt_seen = 0;
    xs = 0xC0FFEE11u;
    for (uint32_t k = 1; cur.tick < TICKS || now <= 10 * 1000000000ull; k++) {
        if (rate) now = (uint64_t)k * 1000000000ull / rate;
        else now += k == 100 ? 500000000ull : 1000000ull * (1 + rnd() % 50);
        acc += (now - last) * RATE;
        last = now;
        /* Naive variant: inputs whose time has passed are noticed per frame. */
        while (alt_seen < 4 && input_ns[alt_seen] <= now) { alt_seen++; alt_pending++; }
        uint32_t n = 0;
        while (acc >= UNIT && n < MAXSTEP) {
            prev = cur;
            /* Inputs latch on the dispatch whose interval contains them. */
            int in = 0;
            while (next_input < 4 && input_ns[next_input] * RATE < (uint64_t)(cur.tick + 1) * UNIT) { next_input++; in++; }
#ifdef DELTA6_MUTANT_FRAME_INPUT
            (void)in; in = (int)alt_pending;                /* mutant: inputs latched per frame */
#endif
            sim_tick(&cur, in);
            sim_tick(&alt, (int)alt_pending); alt_pending = 0;
            if (cur.tick <= TICKS) { h = state_hash(h, &cur); ha = state_hash(ha, &alt); }
            acc -= UNIT; n++;
        }
        if (acc >= UNIT) { r.dropped += (uint32_t)(acc / UNIT); acc %= UNIT; }
        if (now <= 10 * 1000000000ull) r.ticks_at_10s = cur.tick;
        /* Present: two completed states and an alpha, nothing else. */
        uint32_t alpha = (uint32_t)((acc << 16) / UNIT);
        int32_t a = lerp(prev.ax, cur.ax, alpha);
        int32_t lo = prev.ax < cur.ax ? prev.ax : cur.ax, hi = prev.ax < cur.ax ? cur.ax : prev.ax;
        if (a < lo || a > hi) r.bounds++;
        int32_t b = (cur.teleport && !interpolate_teleports) ? cur.bx : lerp(prev.bx, cur.bx, alpha);
        if (cur.teleport) {
            /* After a teleport, a drawn B must be exactly at the new place. */
            if (b != cur.bx) r.smear++;
        }
        r.frames++;
    }
    r.ticks = cur.tick; r.trace = h; r.latch_trace = ha;
    return r;
}

/* The same schedule with a floating-point accumulator in seconds. */
static uint32_t float_ticks(uint32_t rate, int single)
{
    double acc = 0.0; float facc = 0.0f;
    uint32_t ticks = 0;
    for (uint32_t k = 1; k <= rate * 10; k++) {
        double dt = 1.0 / (double)rate;
        if (single) { facc += (float)dt; while (facc >= 1.0f / 30.0f) { facc -= 1.0f / 30.0f; ticks++; } }
        else { acc += dt; while (acc >= 1.0 / 30.0) { acc -= 1.0 / 30.0; ticks++; } }
    }
    return ticks;
}

static int d6_main(void)
{
    static const uint32_t rates[] = { 30, 60, 75, 120, 144, 240, 1000, 0 };
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
#ifdef DELTA6_MUTANT_SMEAR
    const int smear = 1;
#else
    const int smear = 0;
#endif
    for (unsigned i = 0; i < sizeof rates / sizeof rates[0]; i++) {
        Run r = present(rates[i], smear);
        out_s("present "); if (rates[i]) out_u64(rates[i]); else out_s("jitter");
        out_s(" frames "); out_u64(r.frames); out_s(" ticks "); out_u64(r.ticks); out_s(" at10s "); out_u64(r.ticks_at_10s);
        out_s(" dropped "); out_u64(r.dropped);
        out_s(" trace "); out_hex(r.trace, 8); out_s(" frame_latched "); out_hex(r.latch_trace, 8);
        out_s(" bounds "); out_u64(r.bounds); out_s(" smear "); out_u64(r.smear);
        out_nl();
    }
    for (unsigned i = 0; i + 1 < sizeof rates / sizeof rates[0]; i++) {
        out_s("hazard float_ticks "); out_u64(rates[i]); out_sp(); out_u64(float_ticks(rates[i], 0)); out_sp(); out_u64(float_ticks(rates[i], 1)); out_nl();
    }
    return 0;
}
