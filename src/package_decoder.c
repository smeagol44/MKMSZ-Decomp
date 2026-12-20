#include "file_package.h"
/* Flag-1 package reader. The stream is a big-endian size word followed by
 * MSB-first codes. 256 resets the dictionary and 257 ends the stream.
 * Input arrives in 0x5000-byte chunks through file_read_chunk. */
typedef unsigned char byte;
typedef unsigned int u32;
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);

/* Read one code of n bits. Refills the 32-bit window from the chunk. */
#define READ_CODE(code, n)                                                      \
    {                                                                           \
        code = 0;                                                               \
        if (available < n) {                                                    \
            code = bits >> (32 - n);                                            \
            bits = word;                                                        \
            word = *in++;                                                       \
            if (in - buffer >= PACKAGE_CHUNK_BYTES / 4) {                       \
                file_read_chunk(&start, &size, buffer);                         \
                in = buffer;                                                    \
            }                                                                   \
            n -= available;                                                     \
            available = 32;                                                     \
            words_read++;                                                       \
        }                                                                       \
        code |= bits >> (32 - n);                                               \
        available -= n;                                                         \
        bits <<= n;                                                             \
    }

int decode_package_codes(u32 start, u32 size, byte *dest)
{
    int next = PACKAGE_FIRST_PHRASE, width = PACKAGE_INITIAL_BITS;
    int words_read = 1;
    int available = 32;
    /* With this local copy `words_read = 1` lands in the stock schedule slot.
     * Advancing the parameter itself moves it one slot later (Task 7). */
    byte *out = dest;
    u32 *buffer, *in;
    u32 bits, word;
    int n, code, previous_code, length, previous_length;
    byte *previous_output;
    buffer = (u32 *)arena_bump_alloc(PACKAGE_CHUNK_BYTES);
    file_read_chunk(&start, &size, buffer);
    bits = buffer[1];
    word = buffer[2];
    in = buffer + 3;
    for (;;) {
        n = width;
        READ_CODE(code, n);
        if (code == PACKAGE_END) break;
        if (code == PACKAGE_CLEAR) {
            next = PACKAGE_FIRST_PHRASE;
            width = PACKAGE_INITIAL_BITS;
            n = PACKAGE_INITIAL_BITS;
            READ_CODE(code, n);
            if (code == PACKAGE_END) break;
            length = emit_package_phrase(code, out);
            previous_output = out;
            out += length;
            previous_code = code;
            previous_length = length;
        } else if (code < next) {
            length = emit_package_phrase(code, out);
            add_package_phrase(previous_output, previous_length + 1, &next, &width);
            previous_output = out;
            out += length;
            previous_code = code;
            previous_length = length;
        } else {
            /* A valid stream refers to the next slot here. Expand the
             * previous phrase followed by its own first byte. */
            length = emit_package_phrase(previous_code, out);
            emit_package_phrase(field_801114E8[previous_code].data[0], out + length);
            previous_code = code;
            previous_output = out;
            add_package_phrase(out, previous_length + 1, &next, &width);
            out += length + 1;
            previous_length = length + 1;
        }
    }
    words_read -= available == 32;
    arena_rewind((u32)buffer);
    return words_read;
}
