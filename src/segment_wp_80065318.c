#include "actors.h"
typedef struct {
    u16 sequence;
    u16 field2;
    u16 field4, field6, field8;
} SoundRow;
extern SoundRow field_800A1730[];
extern int D_8009A944;
signed char func_80065318(int slot, int x)
{
    int v = field_800A1730[slot].field2;
    int p;
    x = (x + D_8009A944) >> 3;
    p = x + 63;
    if (p < 0) {
        if (p < -63) v -= 63;
        else v += p;
    } else if (p >= 0x80) {
        p = x - 64;
        if (p < 64) v -= p;
        else v -= 63;
    }
    return v;
}
