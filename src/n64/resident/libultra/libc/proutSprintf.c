#include "text_format.h"

char *proutSprintf(char *out, const char *text, unsigned length)
{
    libc_memcpy(out, text, length);
    return out + length;
}
