#include "actors.h"
#include "triples.h"
extern int func_80015F80(int);
extern int func_80015FD8(int limit);

#define ABS(x) ((x) < 0 ? -(x) : (x))

void func_802ECE9C(TripleView *out, TripleSpec *spec)
{
    int r;
    r = spec->limits[0];
    if (r >= 0) r = func_80015F80(r) + 50; else r = func_80015F80(-r) + 50;
    out->delta[0] = spec->limits[0] > 0 ? r : (spec->limits[0] < 0 ? -r : 0);
    out->delta[1] = func_80015FD8(spec->limits[1]);
    out->delta[2] = func_80015FD8(spec->limits[2]);
    r = func_80015F80(ABS(spec->values[0]));
    out->xyz[0] = spec->values[0] > 0 ? r : (spec->values[0] < 0 ? -r : 0);
    out->xyz[1] = spec->values[1];
    out->xyz[2] = spec->values[2];
}
