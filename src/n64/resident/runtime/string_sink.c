#include "text_format.h"

char *string_sink(char *out, const char *text, unsigned length)
{
    copy_bytes_forward(out, text, length);
    return out + length;
}
