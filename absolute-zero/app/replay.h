#ifndef AURORA_REPLAY_H
#define AURORA_REPLAY_H
#include "simulation.h"

/* Delta VII phases plus adjacent nanoseconds, simultaneous edges, mixed
   sources and two cuts. Shared by the clock tests and SDL event replay. */
static const Input replay[] = {
    {33333333, KEYS, RIGHTWARD, true}, {33333334, KEYS, RIGHTWARD, false},
    {99999999, PAD, PULSE, true}, {100000000, PAD, PULSE, false},
    {100000001, KEYS, RIGHTWARD, true}, {180000000, KEYS, RIGHTWARD, false},
    {233000001, PAD, DOWNWARD, true}, {266666000, PAD, DOWNWARD, false},
    {399999500, KEYS, WARP, true}, {400100000, KEYS, WARP, false},
    {533332900, PAD, RIGHTWARD, true}, {600000000, PAD, RIGHTWARD, false},
    {766666500, PAD, PULSE, true}, {766700000, PAD, PULSE, false},
    {999999999, PAD, WARP, true}, {1000000001, PAD, WARP, false},
    {1299999700, KEYS, UPWARD, true}, {1366666000, KEYS, UPWARD, false},
    {1733333000, KEYS, LEFTWARD, true}, {1900000000, KEYS, LEFTWARD, false},
    {2000000000, KEYS, PULSE, true}, {2000000000, KEYS, PULSE, false},
};
#define REPLAY_COUNT (sizeof replay / sizeof replay[0])
#define REPLAY_END (3 * SECOND_NS)
#define REPLAY_DIGEST UINT32_C(0xa7755c63)
#endif
