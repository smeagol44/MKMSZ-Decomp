#include "glyph_text.h"

void func_8001D3F0(int value, int digits)
{
    byte buf[16];
    int i;
    int nibble, shift;
    if (digits > 10) digits = 10;
    /* The shift stays fixed. Observed one-digit calls avoid repeating
     * a nibble or shifting by more than a word. */
    shift = digits * 4 - 4;
    i = 0;
    while (digits--) {
        nibble = (value >> shift) & 0xF;
        if (nibble >= 10) buf[i] = nibble + 'A';
        else buf[i] = nibble + '0';
        i++;
    }
    buf[i] = 0;
    glyph_draw_fixed_text(buf);
}
