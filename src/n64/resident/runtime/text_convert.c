#include "text_format_state.h"

/* `l` marks a 32-bit long. The caller turns `ll` into `L`. */
#define READ_INTEGER(format, values) \
    if ((format)->size == 'l') \
        (format)->value.integer = VARIADIC_WORD(values, long); \
    else if ((format)->size == 'L') \
        (format)->value.integer = VARIADIC_PAIR(values, long long); \
    else \
        (format)->value.integer = VARIADIC_WORD(values, int);
#define PREFIX(character) (prefix[format->prefix_length++] = (character))

/* Read the next argument for one conversion letter and turn it into
 * text. Signs and base prefixes go to `prefix`, digits follow them. */
void text_convert(TextFormat *format, VariadicCursor *values, char kind, char *prefix)
{
    format->prefix_length = format->prefix_zeros = format->text_length = format->text_zeros
        = format->tail_length = format->tail_zeros = 0;
    switch (kind) {
    case 'c':
        PREFIX(VARIADIC_WORD(*values, int));
        break;
    case 'd':
    case 'i':
        READ_INTEGER(format, *values)
        if (format->size == 'h')
            format->value.integer = (short)format->value.integer;
        if (format->value.integer < 0)
            PREFIX('-');
        else if (format->flags & FORMAT_PLUS)
            PREFIX('+');
        else if (format->flags & FORMAT_SPACE)
            PREFIX(' ');
        format->text = &prefix[format->prefix_length];
        text_from_integer(format, kind);
        break;
    case 'x':
    case 'X':
    case 'u':
    case 'o':
        READ_INTEGER(format, *values)
        if (format->size == 'h')
            format->value.integer = (unsigned short)format->value.integer;
        else if (format->size == 0)
            format->value.integer = (unsigned)format->value.integer;
        if (format->flags & FORMAT_ALTERNATE) {
            PREFIX('0');
            if (kind == 'x' || kind == 'X')
                PREFIX(kind);
        }
        format->text = &prefix[format->prefix_length];
        text_from_integer(format, kind);
        break;
    case 'e':
    case 'f':
    case 'g':
    case 'E':
    case 'G':
        format->value.real = VARIADIC_PAIR(*values, double);
        if (format->value.part[0] & 0x8000)
            PREFIX('-');
        else if (format->flags & FORMAT_PLUS)
            PREFIX('+');
        else if (format->flags & FORMAT_SPACE)
            PREFIX(' ');
        format->text = &prefix[format->prefix_length];
        text_from_real(format, kind);
        break;
    case 'n':
        if (format->size == 'h')
            *VARIADIC_WORD(*values, unsigned short *) = format->total;
        else if (format->size == 'l')
            *VARIADIC_WORD(*values, unsigned long *) = format->total;
        else if (format->size == 'L')
            *VARIADIC_WORD(*values, unsigned long long *) = (unsigned)format->total;
        else
            *VARIADIC_WORD(*values, int *) = format->total;
        break;
    case 'p':
        format->value.integer = VARIADIC_WORD(*values, int);
        format->text = &prefix[format->prefix_length];
        text_from_integer(format, 'x');
        break;
    case 's':
        format->text = VARIADIC_WORD(*values, char *);
        format->text_length = string_byte_length(format->text);
        if (format->precision >= 0 && format->text_length > format->precision)
            format->text_length = format->precision;
        break;
    case '%':
        PREFIX('%');
        break;
    default:
        PREFIX(kind);
        break;
    }
}
