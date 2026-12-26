#ifndef BYWARD_CLOCK_H
#define BYWARD_CLOCK_H
/* A fixed-rate simulation clock and the input that belongs to its ticks.
 *
 * Input arrives with the time at which it happened, from any number of
 * devices, and is applied at a tick boundary in that order. What a tick sees
 * therefore depends on the times alone and not on how often the host draws.
 * Actions are single bits whose meaning belongs to the game. */
#include <stdbool.h>
#include <stdint.h>

#define SECOND_NS UINT64_C(1000000000)
enum { CLOCK_QUEUE = 256 };
typedef enum { KEYS, PAD, STICK, SOURCES } Source;

typedef struct {
    uint64_t ns; /* relative to the session's origin */
    Source source;
    unsigned action; /* one bit, or zero to clear this source */
    bool down;
} Input;

typedef struct {
    unsigned hz;
    uint64_t tick; /* complete ticks. Whoever runs the simulation counts them. */
    uint64_t late, consumed;
    unsigned held[SOURCES], count, released; /* last-source releases at the last latch */
    Input queue[CLOCK_QUEUE];
} Clock;

void clock_open(Clock *c, unsigned hz);
/* Whole ticks in ns, and the first nanosecond at which `ticks` are complete. */
uint64_t clock_ticks(const Clock *c, uint64_t ns);
uint64_t clock_ns(const Clock *c, uint64_t ticks);
/* How far `ns` lies into its tick, from 0 up to but not including 1. */
double clock_phase(const Clock *c, uint64_t ns);
/* False: the queue is full or the event is malformed. */
bool clock_input(Clock *c, Input event);
/* Apply what belongs to the tick after c->tick. Returns the held actions and
 * sets those that went down in between, however briefly. `press`, if any,
 * hears every single press in order. */
unsigned clock_latch(Clock *c, unsigned *pressed, void (*press)(void *context, unsigned action), void *context);
#endif
