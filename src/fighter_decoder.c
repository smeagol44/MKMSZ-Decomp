#include "fighter_image.h"

typedef char check_model[sizeof(Model) == 0x68 ? 1 : -1];

/* Both streams are MSB first with one unit of lookahead. If the field
 * straddles units, the low bits of buffer are already zero. Re-read the
 * original width in the split case, as at 8006606C. */
#define BITS(n, size, bits, buffer, next, in) \
    { \
        int take = (n); \
        value = 0; \
        if ((bits) < take) { \
            value = (buffer) >> ((size) - (n)); \
            (buffer) = (next); \
            (next) = *(in)++; \
            take -= (bits); \
            (bits) = (size); \
        } \
        value |= (buffer) >> ((size) - take); \
        (bits) -= take; \
        (buffer) <<= take; \
    }

#define STREAM(n) BITS((n), 32, remain, word, look, source)
#define PIXEL() \
    BITS(depth, 8, left, current, upcoming, pattern); \
    current &= 255

#define READ_ROW() \
    PIXEL(); \
    packed = (u32)value << 24; \
    PIXEL(); \
    packed |= value << 16; \
    PIXEL(); \
    packed |= value << 8; \
    PIXEL(); \
    packed |= value

void decode_fighter_image_blocks(Table *table, u32 *source, int dimensions, u32 *out)
{
    Model *model;
    u16 *pattern_widths;
    int *run_base;
    u16 *run_widths;
    int *pattern_base;
    byte *dictionary, *pattern;
    int width, column_count, pitch, rows, depth, stride, blocks, columns, column, code;
    register int temp __asm__("$2");
    int value, remain, left;
    u32 word, look, packed;
    u32 current, upcoming;
    u32 *second_row;

    word = *source++;
    look = *source++;
    remain = 32;
    STREAM(6);
    rows = table->rows;
    model = &table->models[value];
    depth = model->depth;
    pattern_widths = model->pattern_widths;
    dictionary = (byte *)&table->models[table->count] + model->pattern;
    pattern_base = model->pattern_base;
    run_widths = model->run_widths;
    run_base = model->run_base;

    /* Keep each product on its source line for the -g schedule. */
    width = dimensions & 0xFFFF;
    column_count = width / 4; temp = (dimensions >> 16) / rows; blocks = column_count * temp;
    columns = column_count;
    pitch = width;
    temp = depth << 2; stride = rows * temp / 8;
    column = 0;
    do {
        STREAM(4);
        if (value >= 13) {
            /* The encoded column_count is one less than the transparent run. */
            code = value - 13;
            STREAM(run_widths[code]);
            value += run_base[code];
            blocks -= value + 1;
            if (value >= 0) {
                second_row = (u32 *)((u32)out + pitch);
                do {
                    *out = 0;
                    *second_row++ = 0;
                    column++;
                    out++;
                    if (column == columns) {
                        second_row = (u32 *)((u32)second_row + (rows - 1) * pitch);
                        out = (u32 *)((u32)out + (rows - 1) * pitch);
                        column = 0;
                    }
                    value--;
                } while (value >= 0);
            }
        } else {
            code = value;
            STREAM(pattern_widths[code]);
            value += pattern_base[code];
            pattern = dictionary + value * stride;
            current = *pattern++;
            upcoming = *pattern++;
            left = 8;
            READ_ROW();
            *out = packed;
            READ_ROW();
            *(u32 *)((u32)out + pitch) = packed;
            column++;
            out++;
            if (column == columns) {
                out = (u32 *)((u32)out + (rows - 1) * pitch);
                column = 0;
            }
            blocks--;
        }
    } while (blocks > 0);
}
