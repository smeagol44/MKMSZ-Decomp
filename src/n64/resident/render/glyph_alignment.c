#include "glyph_text.h"
#include "actors.h"

extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern int field_800ED930, field_802ECD98, field_802C0FEC;

void text_draw_repeated_digit(int value, int digits)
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

void text_draw_repeated_digit_aligned(int value, int digits, int digit_base, byte *palette)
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
    glyph_draw_aligned_text(buf, field_800ED930, field_802ECD98, field_802C0FEC, palette, digit_base + 10, 0);
}
