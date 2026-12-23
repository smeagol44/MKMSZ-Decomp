#include "audio_synth.h"

typedef unsigned char byte;
typedef unsigned int u32;

byte *libc_memcpy(byte *dst, const byte *src, u32 count)
{
    byte *out = dst;
    while (count) {
        *out++ = *src++;
        count--;
    }
    return dst;
}
