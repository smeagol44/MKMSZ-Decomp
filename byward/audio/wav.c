/* Demonstration output. The writer never replaces an existing file, so it
 * cannot overwrite the supplied image or an earlier render. The early check
 * only gives a clear error; the exclusive open is the guarantee. */
#include <byward/wess.h>

#include <stdio.h>

static void put16(FILE *f, unsigned v) { fputc((int)(v & 255), f); fputc((int)(v >> 8 & 255), f); }
static void put32(FILE *f, uint32_t v) { put16(f, v & 0xFFFF); put16(f, v >> 16); }

int wess_output_available(const char *path)
{
    FILE *existing = fopen(path, "rb");
    if (existing) { fclose(existing); return 0; }
    return 1;
}

int wess_write_wav(const char *path, const int16_t *pcm, size_t frames, int rate)
{
    if (!path || !wess_output_available(path) || frames > 0x3FFFFFF0u / 4) return 0;
    /* C11 exclusive creation: fails if the path appeared after the check. */
    FILE *f = fopen(path, "wbx");
    if (!f) return 0;
    uint32_t bytes = (uint32_t)(frames * 4);
    fwrite("RIFF", 1, 4, f); put32(f, 36 + bytes); fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16); put16(f, 1); put16(f, 2); put32(f, (uint32_t)rate); put32(f, (uint32_t)rate * 4);
    put16(f, 4); put16(f, 16); fwrite("data", 1, 4, f); put32(f, bytes);
    for (size_t i = 0; i < frames * 2; i++) put16(f, (uint16_t)pcm[i]);
    return fclose(f) == 0;
}
