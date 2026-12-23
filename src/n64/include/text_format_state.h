#ifndef MKMSZ_TEXT_FORMAT_STATE_H
#define MKMSZ_TEXT_FORMAT_STATE_H

#include "text_format.h"

enum {
    FORMAT_SPACE = 1,
    FORMAT_PLUS = 2,
    FORMAT_LEFT = 4,
    FORMAT_ALTERNATE = 8,
    FORMAT_ZERO = 16
};

/* One converted value. It is written as prefix, zeros, text, zeros,
 * tail, zeros. Each count can be zero. */
typedef struct {
    union {
        long long integer;
        unsigned long long natural;
        double real;
        unsigned short part[4];
    } value;
    char *text;
    int prefix_length, prefix_zeros;
    int text_length, text_zeros;
    int tail_length, tail_zeros;
    int precision, width, total;
    unsigned flags;
    char size;
} TextFormat;

typedef char check_text_format[sizeof(void *) != 4 || sizeof(TextFormat) == 0x38 ? 1 : -1];

extern void text_convert(TextFormat *format, VariadicCursor *values, char kind, char *prefix);
extern void text_from_integer(TextFormat *format, char kind);
extern void text_from_real(TextFormat *format, char kind);
extern short real_unpack(short *exponent, unsigned short *parts);
extern void text_place_digits(TextFormat *format, char kind, char *digits, short count, short exponent);

#endif
