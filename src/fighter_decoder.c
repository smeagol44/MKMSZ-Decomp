#include "actors.h"

/* Fighter image type 5. Pattern offsets start after the last model. */
typedef struct {
    int pattern;
    u16 depth, widths[13], zeros[3];
    int base[13], run[3];
} Model;

typedef struct {
    u16 rows, count;
    Model models[0];
} Table;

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

void func_80065E00(Table *table, u32 *source, int dimensions, u32 *out)
{
    Model *model;
    u16 *widths;
    int *run;
    u16 *zeros;
    int *base;
    byte *dictionary, *pattern;
    int width, count, pitch, rows, depth, stride, blocks, columns, column, code;
    register int temp __asm__("$2");
    int value, remain, left;
    u32 word, look, packed;
    u32 current, upcoming;
    u32 *other;

    word = *source++;
    look = *source++;
    remain = 32;
    STREAM(6);
    rows = table->rows;
    model = &table->models[value];
    depth = model->depth;
    widths = model->widths;
    dictionary = (byte *)&table->models[table->count] + model->pattern;
    base = model->base;
    zeros = model->zeros;
    run = model->run;

    /* Keep each product on its source line for the -g schedule. */
    width = dimensions & 0xFFFF;
    count = width / 4; temp = (dimensions >> 16) / rows; blocks = count * temp;
    columns = count;
    pitch = width;
    temp = depth << 2; stride = rows * temp / 8;
    column = 0;
    do {
        STREAM(4);
        if (value >= 13) {
            /* The encoded count is one less than the transparent run. */
            code = value - 13;
            STREAM(zeros[code]);
            value += run[code];
            blocks -= value + 1;
            if (value >= 0) {
                other = (u32 *)((u32)out + pitch);
                do {
                    *out = 0;
                    *other++ = 0;
                    column++;
                    out++;
                    if (column == columns) {
                        other = (u32 *)((u32)other + (rows - 1) * pitch);
                        out = (u32 *)((u32)out + (rows - 1) * pitch);
                        column = 0;
                    }
                    value--;
                } while (value >= 0);
            }
        } else {
            code = value;
            STREAM(widths[code]);
            value += base[code];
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
