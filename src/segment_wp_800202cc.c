#include "actors.h"

byte *copy_bytes_forward(byte *dst, const byte *src, u32 count);

void copy_aligned_or_bytes(byte *dst, byte *src, u32 count)
{
    int *out;
    int *in;
    int words;
    int word0, word1, word2, word3;

    /* The upload path handles aligned words four at a time. Leave all
     * other transfers to the byte-count helper. */
    if ((count & 3) || ((u32)dst & 3) || ((u32)src & 3)) {
        copy_bytes_forward(dst, src, count);
        return;
    }
    out = (int *)dst;
    in = (int *)src;
    words = count >> 2;
    while (words >= 4) {
        word0 = in[0];
        word1 = in[1];
        word2 = in[2];
        word3 = in[3];
        out[0] = word0;
        out[1] = word1;
        out[2] = word2;
        out[3] = word3;
        in += 4;
        out += 4;
        words -= 4;
    }
    while (words > 0) {
        *out++ = *in++;
        words--;
    }
}
