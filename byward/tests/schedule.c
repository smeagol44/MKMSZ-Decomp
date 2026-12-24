#include "replay.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static uint64_t jitter[600];
static uint64_t frame(unsigned rate, unsigned i)
{
    return rate ? i * SECOND_NS / rate : jitter[i];
}

static void trace(unsigned rate)
{
    Simulation s;
    sim_init(&s);
    unsigned next = 0;
    for (unsigned i = 0; s.now < REPLAY_END; ++i) {
        uint64_t ns = frame(rate, i);
        if (ns > REPLAY_END) ns = REPLAY_END;
        while (next < REPLAY_COUNT && replay[next].ns <= ns)
            CHECK(sim_input(&s, replay[next++]));
        CHECK(sim_advance(&s, ns));
        View v = sim_view(&s, true);
        CHECK(v.alpha >= 0 && v.alpha < 1 && v.flashes == s.current.flashes);
        if (v.cut) CHECK(v.x == s.current.x && v.y == s.current.y);
    }
    printf("%4u Hz (0=jitter) %d ticks, %08" PRIx32 "\n", rate, (int)s.tick, s.digest);
    CHECK(s.tick == 90 && s.consumed == REPLAY_COUNT && s.late == 0);
    CHECK(s.current.flashes == 3 && s.digest == REPLAY_DIGEST);
}

/* Independent integer targets for first pose, motion and full position.
   Compare all 16 Delta VII phases, both sampling policies and every frame
   up to the first full position, including the exact tick boundary. */
static void latency(unsigned rate)
{
    uint64_t sums[2][3] = {{0}};
    for (unsigned phase = 0; phase < 16; ++phase) {
        uint64_t ns = ((3 + phase) * SECOND_NS + phase * SECOND_NS / 16) / 30;
        uint64_t boundary = (ns * 30 / SECOND_NS + 1) * SECOND_NS;
        Simulation s;
        sim_init(&s);
        Input e = {ns, KEYS, RIGHTWARD, true};
        CHECK(sim_input(&s, e));
        bool seen[2][3] = {{false}};
        for (unsigned i = 0; !seen[1][2]; ++i) {
            CHECK(i < (rate ? 2 * rate : 600));
            uint64_t t = frame(rate, i);
            CHECK(sim_advance(&s, t));
            for (int mode = 0; mode < 2; ++mode) {
                View v = sim_view(&s, mode != 0);
                bool observed[] = {v.held != 0, v.x > 0, v.x >= STEP};
                uint64_t due[] = {boundary, boundary + mode, boundary + mode * SECOND_NS};
                for (int k = 0; k < 3; ++k) {
                    CHECK(observed[k] == (t * 30 >= due[k]));
                    if (observed[k] && !seen[mode][k]) {
                        sums[mode][k] += t - ns;
                        seen[mode][k] = true;
                    }
                }
            }
        }
    }
    printf("  mean ms, pose/motion/full");
    for (int mode = 0; mode < 2; ++mode)
        printf("  %s %.3f %.3f %.3f", mode ? "blend" : "latest",
               sums[mode][0]/16e6, sums[mode][1]/16e6, sums[mode][2]/16e6);
    puts("");
}

static void edges(void)
{
    Simulation s;
    sim_init(&s);
    for (int i = 3; i >= 0; --i) CHECK(sim_input(&s, replay[i]));
    CHECK(sim_advance(&s, 33333333) && !s.tick);
    CHECK(sim_advance(&s, 33333334) && s.current.x == STEP && s.consumed == 1);
    CHECK(sim_advance(&s, 100000000) && s.current.held == PULSE && s.consumed == 3);
    CHECK(sim_advance(&s, 133333334) && !s.current.held && s.consumed == 4);
    CHECK(!sim_advance(&s, 0));
    CHECK(sim_input(&s, replay[8]) && sim_input(&s, replay[0]) && s.late == 1);
    CHECK(sim_advance(&s, 410000000));
    CHECK(sim_view(&s, true).cut && sim_view(&s, true).x == s.current.x);
    CHECK(sim_advance(&s, 444444444) && !s.current.cut);
    sim_init(&s);
    for (int i = 0; i < QUEUE_SIZE; ++i) CHECK(sim_input(&s, replay[0]));
    CHECK(!sim_input(&s, replay[0]));
    CHECK(sim_advance(&s, 3600 * SECOND_NS + 999999999) && s.tick == 108029);
}

int main(void)
{
    uint32_t x = 0x9e3779b9u;
    for (unsigned i = 1; i < 600; ++i) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        jitter[i] = jitter[i-1] + 1000000 * (1 + x % 50);
    }
    edges();
    const unsigned rates[] = {30, 60, 75, 120, 144, 240, 1000, 0};
    for (unsigned i = 0; i < sizeof rates / sizeof rates[0]; ++i) {
        trace(rates[i]);
        latency(rates[i]);
    }
    return 0;
}
