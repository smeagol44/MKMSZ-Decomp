#include "actors.h"


/* The low 24 bits include the header. A negative control -N repeats
 * the next byte N+1 times. A nonnegative N copies N+1 literals. */
void decode_image_type2(byte *src, byte **output_cursor)
{
    byte repeat;
    int control;
    byte *input;
    byte *dst;
    int remaining;

    input = src + 4;
    dst = *output_cursor;
    remaining = src[0];
    remaining += src[1] << 8;
    remaining += src[2] << 16;
    remaining -= 4;
    while (remaining > 0) {
        control = (signed char)*input++;
        if (control < 0) {
            repeat = *input++;
            remaining -= 2;
            do {
                *dst++ = repeat;
                control++;
            } while (control <= 0);
        } else {
            remaining -= control + 2;
            do {
                *dst++ = *input++;
                control--;
            } while (control >= 0);
        }
    }
    *output_cursor = dst;
}
