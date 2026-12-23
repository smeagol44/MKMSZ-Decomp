#include "text_format_state.h"

enum { PAD_BYTES = 32 };

extern const char field_800B4188[]; /* " +-#0" */
extern const unsigned field_800B4190[];
extern const char field_800B41A8[]; /* "hlL" */
extern char field_800A9430[], field_800A9454[]; /* 32 spaces, 32 zeros */

#define IS_DIGIT(c) ((unsigned char)((c) - '0') < 10)

#define EMIT(from, length) \
    if ((length) > 0) { \
        if (!(out = sink(out, from, length))) \
            return format.total; \
        format.total += (length); \
    }

#define PAD(from, length) \
    if ((length) > 0) { \
        for (left = (length); left > 0; left -= count) { \
            count = (unsigned)left > PAD_BYTES ? PAD_BYTES : left; \
            EMIT(from, count) \
        } \
    }

/* Decimal digits, at most four of them. */
#define NUMBER(value) \
    for (value = 0; IS_DIGIT(*text); ++text) \
        if (value < 999) \
            value = value * 10 + *text - '0';

int text_format(TextSink sink, char *out, const char *start, VariadicCursor values)
{
    TextFormat format;
    char prefix[32];
    const char *text, *found;
    int count, left;
    char c;

    format.total = 0;
    for (;; start = text + 1) {
        for (text = start, c = *text; c != 0 && c != '%'; c = *++text)
            ;
        count = text - start;
        EMIT(start, count)
        if (!c)
            return format.total;
        ++text;
        for (format.flags = 0; (found = string_find_char(field_800B4188, *text)) != 0; ++text)
            format.flags |= field_800B4190[found - field_800B4188];
        if (*text == '*') {
            format.width = VARIADIC_WORD(values, int);
            if (format.width < 0) {
                format.width = -format.width;
                format.flags |= FORMAT_LEFT;
            }
            ++text;
        } else {
            NUMBER(format.width)
        }
        if (*text != '.') {
            format.precision = -1;
        } else {
            ++text;
            if (*text == '*') {
                format.precision = VARIADIC_WORD(values, int);
                ++text;
            } else {
                NUMBER(format.precision)
            }
        }
        format.size = string_find_char(field_800B41A8, *text) ? *text++ : 0;
        if (format.size == 'l' && *text == 'l') {
            format.size = 'L';
            ++text;
        }
        text_convert(&format, &values, *text, prefix);
        format.width -= format.prefix_length + format.prefix_zeros + format.text_length
                        + format.text_zeros + format.tail_length + format.tail_zeros;
        if (!(format.flags & FORMAT_LEFT))
            PAD(field_800A9430, format.width)
        EMIT(prefix, format.prefix_length)
        PAD(field_800A9454, format.prefix_zeros)
        EMIT(format.text, format.text_length)
        PAD(field_800A9454, format.text_zeros)
        EMIT(format.text + format.text_length, format.tail_length)
        PAD(field_800A9454, format.tail_zeros)
        if (format.flags & FORMAT_LEFT)
            PAD(field_800A9430, format.width)
    }
}
