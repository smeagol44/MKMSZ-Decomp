/* Delta VII scheduling probe: responsiveness of fixed-step simulation.
 *
 * Delta VI showed that a 30 Hz integer-time simulation with presentation-only
 * interpolation gives the same trace at every display rate. It did not
 * measure how soon an abrupt input becomes visible. This fixture does.
 *
 * Simulation: tick k covers [(k-1)T, kT) with T = 1/30 s and is complete at
 * time kT. Time is integer nanoseconds; the accumulator counts ns x 30, so a
 * tick is exactly 10^9 units. An input carries its own timestamp and is
 * latched by the tick whose interval contains it. A latched input sets a
 * discrete pose and a velocity of 300 units per tick (the actor was at rest).
 *
 * Presentation at each frame time draws either
 *   latest  the most recent complete state, or
 *   interp  a blend of the two most recent states with alpha equal to the
 *           time since the last boundary over T; the pose is never blended.
 * For each event we report, in nanoseconds after the event, the first frame
 * that shows the new pose, the first frame whose drawn position differs from
 * the input-free run, and the first frame that draws the latching tick's
 * position in full. Synthetic only; nothing here reads src/ or game data.
 */
#include "emit.h"

#define UNITS_PER_TICK 1000000000LL       /* ns x 30 per tick */
#define SPEED 300

static uint32_t xs = 0x9E3779B9u;
static uint32_t rnd(void) { xs ^= xs << 13; xs ^= xs >> 17; xs ^= xs << 5; return xs; }

typedef struct { int64_t pos; int pose; int64_t vel; } State;

/* Frame time j of a schedule, in ns. rate 0 is the jittered schedule. */
static int64_t frame_time(int rate, int64_t j, const int64_t *jitter)
{
    return rate ? j * 1000000000LL / rate : jitter[j];
}

static void measure(int rate, int64_t event_ns, const int64_t *jitter, int64_t nframes, int64_t res[2][3])
{
    State prev = {0, 0, 0}, cur = {0, 0, 0};
    int64_t ticks = 0;                       /* completed ticks */
    int latched = 0;
    for (int p = 0; p < 2; p++) for (int m = 0; m < 3; m++) res[p][m] = -1;
    prev = cur;
    for (int64_t j = 0; j < nframes; j++) {
        int64_t now = frame_time(rate, j, jitter);
        int64_t units = now * 30;
        while ((ticks + 1) * UNITS_PER_TICK <= units) {   /* run every tick complete by now */
            ticks++;
            prev = cur;
            int64_t start = (ticks - 1) * UNITS_PER_TICK, end = ticks * UNITS_PER_TICK;
#ifdef DELTA7_MUTANT_LATE_LATCH
            if (!latched && event_ns * 30 > start && event_ns * 30 <= end)   /* mutant: a boundary goes to the earlier tick */
#else
            if (!latched && event_ns * 30 >= start && event_ns * 30 < end)
#endif
            { cur.vel = SPEED; cur.pose = 1; latched = (int)ticks; }
            cur.pos += cur.vel;
        }
        if (now < event_ns) continue;
        int64_t alpha = units - ticks * UNITS_PER_TICK;      /* 0 .. 10^9 - 1 */
        int64_t full_pos = latched ? SPEED : 1;              /* position of the latching tick */
        for (int policy = 0; policy < 2; policy++) {
            int pose = cur.pose;
            /* drawn position x 10^9, so the blend stays exact (fits 64 bits here) */
            int64_t drawn = policy == 0 ? cur.pos * UNITS_PER_TICK
                                        : prev.pos * UNITS_PER_TICK + (cur.pos - prev.pos) * alpha;
            int64_t lat = now - event_ns;
            if (res[policy][0] < 0 && pose) res[policy][0] = lat;
            if (res[policy][1] < 0 && drawn != 0) res[policy][1] = lat;
            if (res[policy][2] < 0 && latched && drawn >= full_pos * UNITS_PER_TICK) res[policy][2] = lat;
        }
        if (res[1][2] >= 0 && res[0][2] >= 0) break;
    }
}

static int d6_main(void)
{
    static const int rates[] = {30, 60, 75, 120, 144, 240, 1000, 0};
    static int64_t jitter[600];
    int64_t t = 0;
    for (int j = 0; j < 600; j++) { jitter[j] = t; t += 1000000LL * (1 + (int64_t)(rnd() % 50)); }
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
    for (unsigned r = 0; r < sizeof rates / sizeof rates[0]; r++) {
        for (int e = 0; e < 16; e++) {
            /* Events at fixed phases of ticks 3..18, including boundaries. */
            int64_t tick_ns_x30 = (int64_t)(3 + e) * UNITS_PER_TICK;
            static const int64_t phase[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
            int64_t ev = (tick_ns_x30 + phase[e] * UNITS_PER_TICK / 16) / 30;
            int64_t res[2][3];
            measure(rates[r], ev, jitter, rates[r] ? 30 * rates[r] : 600, res);
            out_s("resp "); out_u64((uint64_t)rates[r]); out_sp(); out_i64(ev);
            for (int p = 0; p < 2; p++) for (int m = 0; m < 3; m++) { out_sp(); out_i64(res[p][m]); }
            out_nl();
        }
    }
    return 0;
}
