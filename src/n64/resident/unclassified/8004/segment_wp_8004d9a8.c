#include "actors.h"
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_skip_phases(u16);
void combo_select_animation(u16 arg)
{
    u16 lo = arg & 0xFF;
    u16 hi = arg >> 8;
    if (hi & 0x80) {
        animation_select_stream(1, hi & 0x7F);
    } else {
        animation_select_stream(0, hi);
    }
    animation_skip_phases(lo);
}
