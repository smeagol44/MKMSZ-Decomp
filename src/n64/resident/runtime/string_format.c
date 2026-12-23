#include "text_format.h"

int string_format(char *out, const char *format, ...)
{
    int length;
    VariadicCursor values;
    VARIADIC_START(values, format);
    length = text_format(string_sink, out, format, values);
    if (length >= 0)
        out[length] = 0;
    return length;
}
