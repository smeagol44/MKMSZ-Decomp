#include "text_format.h"

int libc_sprintf(char *out, const char *format, ...)
{
    int length;
    VariadicCursor values;
    VARIADIC_START(values, format);
    length = _Printf(proutSprintf, out, format, values);
    if (length >= 0)
        out[length] = 0;
    return length;
}
