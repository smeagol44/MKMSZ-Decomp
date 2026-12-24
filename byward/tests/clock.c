/* The clock at rates of its own. absolute-zero/tests/night_signal.c drives it
 * through whole recorded sessions. */
#include <byward/clock.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); return 1; } } while (0)

static void note(void *context, unsigned action)
{
    unsigned *order = context;
    *order = *order * 16 + action;
}

int main(void)
{
    static const unsigned rates[] = {1, 25, 30, 60, 144};
    Clock c;
    for (unsigned i = 0; i < sizeof rates / sizeof *rates; i++) {
        clock_open(&c, rates[i]);
        CHECK(clock_ticks(&c, SECOND_NS) == rates[i] && clock_ticks(&c, 10000 * SECOND_NS) == 10000ull * rates[i]);
        for (uint64_t n = 1; n < 1000; n++) {
            /* The first nanosecond of a tick, and the one before. */
            const uint64_t ns = clock_ns(&c, n);
            CHECK(clock_ticks(&c, ns) == n && clock_ticks(&c, ns - 1) == n - 1);
            CHECK(clock_phase(&c, ns) >= 0 && clock_phase(&c, ns) < 1e-6 && clock_phase(&c, ns - 1) > 0.999);
        }
    }
    /* Two sources hold one action. A tap inside one tick is still seen. */
    clock_open(&c, 50); /* ticks of 20 ms */
    const Input events[] = {{30000000, PAD, 2, true},   {5000000, KEYS, 1, true}, {6000000, KEYS, 1, false},
                            {7000000, KEYS, 4, true},   {8000000, PAD, 4, true},  {25000000, KEYS, 4, false},
                            {45000000, PAD, 0, false}};
    for (unsigned i = 0; i < sizeof events / sizeof *events; i++) CHECK(clock_input(&c, events[i]));
    CHECK(!clock_input(&c, (Input){0, KEYS, 3, true}) && !clock_input(&c, (Input){0, SOURCES, 1, true}));
    unsigned pressed, order = 0;
    CHECK(clock_latch(&c, &pressed, note, &order) == 4 && pressed == 5);
    ++c.tick;
    CHECK(order == 0x144); /* each source's own press, in the order of time */
    CHECK(clock_latch(&c, &pressed, NULL, NULL) == (2 | 4) && pressed == 2 && c.consumed == 6);
    ++c.tick;
    CHECK(clock_latch(&c, &pressed, NULL, NULL) == 0 && !pressed && !c.count && !c.late);
    ++c.tick;
    /* Something from a tick that is over counts as late and still applies. */
    CHECK(clock_input(&c, (Input){1, KEYS, 8, true}) && c.late == 1);
    CHECK(clock_latch(&c, &pressed, NULL, NULL) == 8 && pressed == 8);
    for (int i = 0; i < CLOCK_QUEUE; i++) CHECK(clock_input(&c, events[0]));
    CHECK(!clock_input(&c, events[0]));
    puts("Tick boundaries, input order, taps, late input and a full queue passed");
    return 0;
}
