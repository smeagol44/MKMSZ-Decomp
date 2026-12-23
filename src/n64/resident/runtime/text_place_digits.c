#include "text_format_state.h"

extern char field_800B43B0[]; /* "0" */

/* The point is written when digits follow or the flag asks for it. */
#define WANTS_POINT(format) ((format)->precision > 0 || (format)->flags & FORMAT_ALTERNATE)

/* Lay out rounded digits as a plain number or with an exponent. */
void text_place_digits(TextFormat *format, char kind, char *digits, short count, short exponent)
{
    if (count <= 0) {
        count = 1;
        digits = field_800B43B0;
    }
    if (kind == 'f'
        || (kind == 'g' || kind == 'G') && exponent >= -4 && exponent < format->precision) {
        ++exponent;
        if (kind != 'f') {
            if (!(format->flags & FORMAT_ALTERNATE) && count < format->precision)
                format->precision = count;
            if ((format->precision -= exponent) < 0)
                format->precision = 0;
        }
        if (exponent <= 0) {
            format->text[format->text_length++] = '0';
            if (WANTS_POINT(format))
                format->text[format->text_length++] = '.';
            if (format->precision < -exponent)
                exponent = -format->precision;
            format->text_zeros = -exponent;
            format->precision += exponent;
            if (format->precision < count)
                count = format->precision;
            copy_bytes_forward(&format->text[format->text_length], digits,
                               format->tail_length = count);
            format->tail_zeros = format->precision - count;
        } else if (count < exponent) {
            copy_bytes_forward(&format->text[format->text_length], digits, count);
            format->text_length += count;
            format->text_zeros = exponent - count;
            if (WANTS_POINT(format)) {
                format->text[format->text_length] = '.';
                ++format->tail_length;
            }
            format->tail_zeros = format->precision;
        } else {
            copy_bytes_forward(&format->text[format->text_length], digits, exponent);
            format->text_length += exponent;
            count -= exponent;
            if (WANTS_POINT(format))
                format->text[format->text_length++] = '.';
            if (format->precision < count)
                count = format->precision;
            copy_bytes_forward(&format->text[format->text_length], digits + exponent, count);
            format->text_length += count;
            format->text_zeros = format->precision - count;
        }
    } else {
        if (kind == 'g' || kind == 'G') {
            if (count < format->precision)
                format->precision = count;
            if (--format->precision < 0)
                format->precision = 0;
            kind = kind == 'g' ? 'e' : 'E';
        }
        format->text[format->text_length++] = *digits++;
        if (WANTS_POINT(format))
            format->text[format->text_length++] = '.';
        if (format->precision > 0) {
            if (format->precision < --count)
                count = format->precision;
            copy_bytes_forward(&format->text[format->text_length], digits, count);
            format->text_length += count;
            format->text_zeros = format->precision - count;
        }
        /* The digits are out. Reuse their cursor for the exponent. */
        digits = &format->text[format->text_length];
        *digits++ = kind;
        if (exponent >= 0) {
            *digits++ = '+';
        } else {
            *digits++ = '-';
            exponent = -exponent;
        }
        if (exponent >= 100) {
            if (exponent >= 1000) {
                *digits++ = exponent / 1000 + '0';
                exponent %= 1000;
            }
            *digits++ = exponent / 100 + '0';
            exponent %= 100;
        }
        *digits++ = exponent / 10 + '0';
        exponent %= 10;
        *digits++ = exponent + '0';
        format->tail_length = digits - &format->text[format->text_length];
    }
    if ((format->flags & (FORMAT_LEFT | FORMAT_ZERO)) == FORMAT_ZERO) {
        int length = format->prefix_length + format->text_length + format->text_zeros
                     + format->tail_length + format->tail_zeros;
        if (length < format->width)
            format->prefix_zeros = format->width - length;
    }
}
