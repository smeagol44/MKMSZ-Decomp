#include "text_format_state.h"
#include "wide_math.h"

enum { DIGITS = 24 };

extern char field_800A94A0[], field_800A94B4[]; /* lower and upper case digits */

/* Write the value in base 8, 10 or 16. Digits collect from the end of
 * the buffer. */
void text_from_integer(TextFormat *format, char kind)
{
    char buffer[DIGITS];
    WideDivision step;
    unsigned long long value;
    const char *digits;
    int base, at;

    digits = kind == 'X' ? field_800A94B4 : field_800A94A0;
    base = kind == 'o' ? 8 : kind != 'x' && kind != 'X' ? 10 : 16;
    at = DIGITS;
    value = format->value.integer;
    if ((kind == 'd' || kind == 'i') && format->value.integer < 0)
        value = -value;
    if (value != 0 || format->precision != 0)
        buffer[--at] = digits[value % base];
    format->value.integer = value / base;
    while (format->value.integer > 0 && at > 0) {
        step = wide_divide(format->value.integer, base);
        format->value.integer = step.quotient;
        buffer[--at] = digits[step.remainder];
    }
    format->text_length = DIGITS - at;
    copy_bytes_forward(format->text, buffer + at, format->text_length);
    if (format->text_length < format->precision)
        format->prefix_zeros = format->precision - format->text_length;
    if (format->precision < 0 && (format->flags & (FORMAT_LEFT | FORMAT_ZERO)) == FORMAT_ZERO) {
        at = format->width - format->prefix_length - format->prefix_zeros - format->text_length;
        if (at > 0)
            format->prefix_zeros += at;
    }
}
