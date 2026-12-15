/* Flag-1 package reader. The stream is a big-endian size word followed by
 * MSB-first codes. 256 resets the dictionary and 257 ends the stream.
 * Input arrives in 0x5000-byte chunks through file_read_chunk. */
typedef unsigned char byte;
typedef unsigned int u32;
typedef struct {
    int length;
    byte *data;
} Phrase;

extern Phrase *field_801114E8;
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern void file_read_chunk(u32 *, u32 *, void *);
extern int func_8007C998(int, byte *);
extern void func_8007C938(byte *, int, int *, int *);

/* Read one code of n bits. Refills the 32-bit window from the chunk. */
#define READ_CODE(code, n)                                                    \
    {                                                                         \
        code = 0;                                                             \
        if (avail < n) {                                                      \
            code = bits >> (32 - n);                                          \
            bits = word;                                                      \
            word = *in++;                                                     \
            if (in - buffer >= 0x1400) {                                      \
                file_read_chunk(&start, &size, buffer);                       \
                in = buffer;                                                  \
            }                                                                 \
            n -= avail;                                                       \
            avail = 32;                                                       \
            words++;                                                          \
        }                                                                     \
        code |= bits >> (32 - n);                                             \
        avail -= n;                                                           \
        bits <<= n;                                                           \
    }

int func_8007C620(u32 start, u32 size, byte *dest)
{
    int next = 0x102, width = 9;
    int words = 1;
    int avail = 32;
    /* The ROM keeps the incoming pointer in its own register. Copying the
     * parameter into a local reproduces the schedule of `words = 1`; with
     * the parameter written directly GCC moves that constant one slot. */
    byte *out = dest;
    u32 *buffer, *in;
    u32 bits, word;
    int n, code, old, length, last;
    byte *prev;
    buffer = (u32 *)arena_bump_alloc(0x5000);
    file_read_chunk(&start, &size, buffer);
    bits = buffer[1];
    word = buffer[2];
    in = buffer + 3;
    for (;;) {
        n = width;
        READ_CODE(code, n);
        if (code == 257) break;
        if (code == 256) {
            next = 0x102;
            width = 9;
            n = 9;
            READ_CODE(code, n);
            if (code == 257) break;
            length = func_8007C998(code, out);
            prev = out;
            out += length;
            old = code;
            last = length;
        } else if (code < next) {
            length = func_8007C998(code, out);
            func_8007C938(prev, last + 1, &next, &width);
            prev = out;
            out += length;
            old = code;
            last = length;
        } else {
            length = func_8007C998(old, out);
            func_8007C998(field_801114E8[old].data[0], out + length);
            old = code;
            prev = out;
            func_8007C938(out, last + 1, &next, &width);
            out += length + 1;
            last = length + 1;
        }
    }
    words -= avail == 32;
    arena_rewind((u32)buffer);
    return words;
}
