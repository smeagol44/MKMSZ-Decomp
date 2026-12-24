#ifndef BYWARD_PACING_H
#define BYWARD_PACING_H
#include <stdint.h>

/* Frame times and frame caps. Neither touches the simulation clock. */
enum { METER_LENGTH = 120 };
typedef struct {
    float fps, mean_ms, peak_ms;
    float intervals[METER_LENGTH]; /* a ring, in milliseconds */
    unsigned cursor, samples;
} Meter;
#ifdef __cplusplus
extern "C" {
#endif
void meter_add(Meter *m, uint64_t interval_ns);

typedef struct {
    uint64_t start, slot; /* host time in ns, and slots since */
    unsigned cap;
} Pace;
/* Wait for the next slot at `cap` frames per second. Slots share one start,
 * so waits don't add up, and missed ones are skipped. Zero never waits. */
void pace_wait(Pace *p, unsigned cap);
#ifdef __cplusplus
}
#endif
#endif
