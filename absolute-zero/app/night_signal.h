#ifndef AZ_NIGHT_SIGNAL_H
#define AZ_NIGHT_SIGNAL_H
#include "session.h"

/* The timing demo: a beacon that needs no game data. Its scripted run checks
 * input order, tick boundaries and pacing on any machine. */
enum { NIGHT_STEP = 5 };
typedef struct {
    int x, y;
    unsigned held, flashes;
    bool cut;
} Beacon;
typedef struct {
    Beacon previous, current;
} NightSignal;

bool night_advance(NightSignal *n, Session *s, uint64_t now);
View night_view(const NightSignal *n, const Session *s, bool interpolate);
#endif
