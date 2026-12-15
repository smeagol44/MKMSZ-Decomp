#include "action_calls.h"
#include "triples.h"
extern int func_80015F80(int);
extern int func_80015FD8(int limit);

void overlay_fortress_func_802ECE30(TripleView *out, TripleSpec *spec)
{
    out->delta[0] = 0;
    out->delta[1] = (short) -func_80015F80((int) spec->limits[1]);
    out->delta[2] = 0;
    out->xyz[0] = 0;
    out->xyz[1] = 0;
    out->xyz[2] = 0;
    out->position[0] = (u16) (out->position[0] + func_80015FD8(0x1E0));
    out->position[2] = (u16) (out->position[2] + func_80015FD8(0x1E0));
}
