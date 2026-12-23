#include "text_format_state.h"
#include "wide_math.h"

enum { CHUNK = 8, MOST_DIGITS = 19 };

extern const double field_800B4350[]; /* 10 to the powers 1, 2, 4, 8, ... 256 */
extern const char field_800B4398[4], field_800B439C[4]; /* "NaN", "Inf" */

/* Turn the value into decimal digits, round them and lay them out. */
void text_from_real(TextFormat *format, char kind)
{
    char buffer[32];
    char *digit = buffer;
    double value = format->value.real;
    short exponent, state, count;

    if (format->precision < 0)
        format->precision = 6;
    else if (format->precision == 0 && (kind == 'g' || kind == 'G'))
        format->precision = 1;
    state = real_unpack(&exponent, format->value.part);
    if (state > 0) {
        __builtin_memcpy(format->text, state == 2 ? field_800B4398 : field_800B439C,
                         format->text_length = 3);
        return;
    }
    if (state == 0) {
        count = 0;
        exponent = 0;
    } else {
        int bits, power, wanted;

        if (value < 0)
            value = -value;
        exponent = exponent * 30103 / 100000 - 4;
        if (exponent < 0) {
            bits = (-exponent + 3) & ~3;
            exponent = -bits;
            for (power = 0; bits > 0; bits >>= 1, ++power)
                if (bits & 1)
                    value *= field_800B4350[power];
        } else if (exponent > 0) {
            double factor = 1.0;
            exponent &= ~3;
            for (bits = exponent, power = 0; bits > 0; bits >>= 1, ++power)
                if (bits & 1)
                    factor *= field_800B4350[power];
            value /= factor;
        }

        wanted = format->precision + (kind == 'f' ? exponent + 10 : 6);
        if (wanted > MOST_DIGITS)
            wanted = MOST_DIGITS;
        *digit++ = '0';
        while (wanted > 0 && value > 0) {
            int low = value;
            int left;
            LongDivision step;
            wanted -= CHUNK;
            if (wanted > 0)
                value = (value - low) * 1e8;
            digit += CHUNK;
            for (left = CHUNK; low > 0 && --left >= 0;) {
                step = long_divide(low, 10);
                *--digit = step.remainder + '0';
                low = step.quotient;
            }
            while (--left >= 0)
                *--digit = '0';
            digit += CHUNK;
        }
        wanted = digit - &buffer[1];
        for (digit = &buffer[1], exponent += CHUNK - 1; *digit == '0'; ++digit) {
            --wanted;
            --exponent;
        }

        count = format->precision + (kind == 'f' ? exponent + 1 : kind == 'e' || kind == 'E');
        if (wanted < count)
            count = wanted;
        if (count > 0) {
            char drop = count < wanted && digit[count] >= '5' ? '9' : '0';
            int last = count;
            while (digit[--last] == drop)
                --count;
            if (drop == '9')
                ++digit[last];
            if (last < 0) {
                --digit;
                ++count;
                ++exponent;
            }
        }
    }
    text_place_digits(format, kind, digit, count, exponent);
}
