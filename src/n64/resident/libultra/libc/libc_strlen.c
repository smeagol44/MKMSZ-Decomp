#include "audio_synth.h"


int libc_strlen(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return p - s;
}
