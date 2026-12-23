#include "stage_sound.h"

extern int D_8009A944;
signed char sfx_attenuate_level(int slot, int x)
{
    int level = sound_descriptors[slot].primary.word;
    int p;
    x = (int)((u32)x + D_8009A944) >> 3;
    p = x + 63;
    if (p < 0) {
        if (p < -63) level -= 63;
        else level += p;
    } else if (p >= 0x80) {
        p = x - 64;
        if (p < 64) level -= p;
        else level -= 63;
    }
    return level;
}
