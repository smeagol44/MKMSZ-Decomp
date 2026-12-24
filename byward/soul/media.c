/* PNG pictures and WAV sounds, as far as packages use them. */
#include <byward/deflate.h>
#include <byward/soul.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool because(char error[SOUL_REASON], const char *reason)
{
    snprintf(error, SOUL_REASON, "%s", reason);
    return false;
}

static uint32_t big(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void put_big(uint8_t *p, uint32_t n)
{
    for (int i = 0; i < 4; ++i) p[i] = (uint8_t)(n >> (24 - 8 * i));
}

static const uint8_t mark[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};

static uint8_t predicted(int kind, int left, int up, int corner)
{
    if (kind == 1) return (uint8_t)left;
    if (kind == 2) return (uint8_t)up;
    if (kind == 3) return (uint8_t)((left + up) / 2);
    const int p = left + up - corner, a = abs(p - left), b = abs(p - up), c = abs(p - corner);
    return (uint8_t)(a <= b && a <= c ? left : b <= c ? up : corner);
}

bool soul_png_read(const uint8_t *data, size_t size, SoulPicture *out, char error[SOUL_REASON])
{
    memset(out, 0, sizeof *out);
    if (size < 33 || memcmp(data, mark, 8) || memcmp(data + 12, "IHDR", 4)) return because(error, "not a PNG picture");
    const uint32_t width = big(data + 16), height = big(data + 20);
    const int depth = data[24], type = data[25];
    const int channels = type == 0 || type == 3 ? 1 : type == 2 ? 3 : type == 4 ? 2 : type == 6 ? 4 : 0;
    if (!channels || (depth != 8 && !(type == 3 && (depth == 1 || depth == 2 || depth == 4)))) return because(error, "a PNG with 8 bits for each channel or fewer colors is needed");
    if (data[28]) return because(error, "an interlaced PNG");
    if (!width || !height || width > SOUL_WIDEST || height > SOUL_WIDEST) return because(error, "larger than 1024 pixels");
    const size_t row = ((size_t)width * (size_t)(channels * depth) + 7) / 8, wanted = (row + 1) * height;
    uint8_t *packed = malloc(size), *plain = malloc(wanted);
    size_t held = 0;
    bool good = packed && plain, ended = false;
    int colors = 0;
    memset(out->palette, 255, sizeof out->palette);
    for (size_t at = 8; good && !ended && size - at >= 12;) {
        const size_t length = big(data + at);
        const uint8_t *body = data + at + 8;
        if (length > size - at - 12 || crc32_bytes(0, data + at + 4, length + 4) != big(body + length)) {
            good = false;
            break;
        }
        if (!memcmp(data + at + 4, "PLTE", 4))
            for (colors = 0; colors < 256 && 3 * (size_t)colors + 3 <= length; ++colors) memcpy(out->palette[colors], body + 3 * colors, 3);
        else if (!memcmp(data + at + 4, "tRNS", 4) && type == 3)
            for (size_t i = 0; i < length && i < 256; ++i) out->palette[i][3] = body[i];
        else if (!memcmp(data + at + 4, "IDAT", 4)) {
            memcpy(packed + held, body, length);
            held += length;
        } else if (!memcmp(data + at + 4, "IEND", 4))
            ended = true;
        at += length + 12;
    }
    good = good && ended && held > 6 && (type != 3 || colors) && inflate_bytes(packed + 2, held - 2, plain, wanted) == wanted;
    const size_t step = channels * depth >= 8 ? (size_t)(channels * depth) / 8 : 1;
    for (size_t y = 0; good && y < height; ++y) {
        uint8_t *now = plain + y * (row + 1) + 1;
        const uint8_t *up = y ? now - (row + 1) : NULL;
        const int kind = now[-1];
        if (kind > 4) good = false;
        for (size_t x = 0; good && kind && x < row; ++x)
            now[x] = (uint8_t)(now[x] + predicted(kind, x >= step ? now[x - step] : 0, up ? up[x] : 0, up && x >= step ? up[x - step] : 0));
    }
    if (good) out->pixels = malloc((size_t)width * height * (type == 3 ? 1 : 4));
    good = good && out->pixels;
    for (size_t y = 0; good && y < height; ++y)
        for (size_t x = 0; x < width; ++x) {
            const uint8_t *p = plain + y * (row + 1) + 1;
            uint8_t *q = out->pixels + (y * width + x) * (type == 3 ? 1 : 4);
            if (type == 3) {
                *q = (uint8_t)(p[x * (size_t)depth / 8] >> (8 - depth - (int)(x * (size_t)depth % 8)) & ((1 << depth) - 1));
                if (*q >= colors) *q = 0;
                continue;
            }
            p += x * (size_t)channels;
            for (int c = 0; c < 3; ++c) q[c] = p[channels < 3 ? 0 : c];
            q[3] = channels == 2 ? p[1] : channels == 4 ? p[3] : 255;
        }
    free(packed);
    free(plain);
    out->width = (int)width;
    out->height = (int)height;
    out->colors = type == 3 ? colors : 0;
    return good || because(error, "a damaged PNG picture");
}

static uint8_t *chunk(uint8_t *to, const char *name, const uint8_t *body, size_t size)
{
    put_big(to, (uint32_t)size);
    memcpy(to + 4, name, 4);
    if (size) memcpy(to + 8, body, size);
    put_big(to + 8 + size, crc32_bytes(0, to + 4, size + 4));
    return to + 12 + size;
}

uint8_t *soul_png_write(const SoulPicture *p, size_t *size)
{
    const size_t row = (size_t)p->width * (p->colors ? 1 : 4), plain_size = (row + 1) * (size_t)p->height;
    uint8_t *plain = malloc(plain_size), *out = NULL, *packed = NULL;
    size_t held = 0;
    uint32_t a = 1, b = 0;
    if (!plain) return NULL;
    for (size_t y = 0; y < (size_t)p->height; ++y) {
        plain[y * (row + 1)] = 0;
        memcpy(plain + y * (row + 1) + 1, p->pixels + y * row, row);
    }
    for (size_t i = 0; i < plain_size; ++i) {
        a = (a + plain[i]) % 65521;
        b = (b + a) % 65521;
    }
    packed = deflate_bytes(plain, plain_size, &held);
    uint8_t *body = packed ? malloc(held + 6) : NULL;
    if (body) out = malloc(held + 6 + 25 + 12 * 4 + 768 + 256 + 8);
    if (out) {
        uint8_t head[13] = {0}, colors[768], clear[256], *at = out + 8;
        body[0] = 0x78;
        body[1] = 1;
        memcpy(body + 2, packed, held);
        put_big(body + 2 + held, b << 16 | a);
        memcpy(out, mark, 8);
        put_big(head, (uint32_t)p->width);
        put_big(head + 4, (uint32_t)p->height);
        head[8] = 8;
        head[9] = p->colors ? 3 : 6;
        at = chunk(at, "IHDR", head, sizeof head);
        for (int i = 0; i < p->colors; ++i) {
            memcpy(colors + 3 * i, p->palette[i], 3);
            clear[i] = p->palette[i][3];
        }
        if (p->colors) {
            at = chunk(at, "PLTE", colors, 3 * (size_t)p->colors);
            at = chunk(at, "tRNS", clear, (size_t)p->colors);
        }
        at = chunk(at, "IDAT", body, held + 6);
        at = chunk(at, "IEND", NULL, 0);
        *size = (size_t)(at - out);
    }
    free(plain);
    free(packed);
    free(body);
    return out;
}

/* ---- Sounds -------------------------------------------------------------- */

static uint32_t little(const uint8_t *p, int bytes)
{
    uint32_t n = 0;
    while (bytes--) n = n << 8 | p[bytes];
    return n;
}

static uint8_t *put_little(uint8_t *p, uint32_t n, int bytes)
{
    while (bytes--) {
        *p++ = (uint8_t)n;
        n >>= 8;
    }
    return p;
}

bool soul_wav_read(const uint8_t *data, size_t size, SoulSound *out, char error[SOUL_REASON])
{
    int channels = 0, bits = 0;
    memset(out, 0, sizeof *out);
    out->loop = -1;
    if (size < 12 || memcmp(data, "RIFF", 4) || memcmp(data + 8, "WAVE", 4)) return because(error, "not a WAV sound");
    for (size_t at = 12; size - at >= 8;) {
        const uint8_t *body = data + at + 8;
        size_t length = little(data + at + 4, 4);
        if (length > size - at - 8) length = size - at - 8;
        if (!memcmp(data + at, "fmt ", 4) && length >= 16) {
            const unsigned kind = little(body, 2);
            channels = (int)little(body + 2, 2);
            out->rate = (int)little(body + 4, 4);
            bits = (int)little(body + 14, 2);
            if ((kind != 1 && kind != 0xfffe) || channels < 1 || channels > 2 || (bits != 8 && bits != 16) || out->rate < 1000 || out->rate > 48000)
                return because(error, "a WAV sound of 8 or 16 bits, one or two channels and up to 48000 Hz is needed");
        } else if (!memcmp(data + at, "data", 4) && channels && !out->samples) {
            const size_t frame = (size_t)(channels * bits / 8), count = length / frame;
            if (!count || count > SOUL_LARGEST / 2 || !(out->samples = malloc(count * sizeof *out->samples))) return because(error, "a WAV sound without samples");
            out->count = (int)count;
            for (size_t i = 0; i < count; ++i) {
                int sum = 0;
                for (int c = 0; c < channels; ++c) {
                    const uint8_t *p = body + i * frame + (size_t)(c * bits / 8);
                    sum += bits == 8 ? (p[0] - 128) * 256 : (int16_t)little(p, 2);
                }
                out->samples[i] = (int16_t)(sum / channels);
            }
        } else if (!memcmp(data + at, "smpl", 4) && length >= 60 && little(body + 28, 4)) {
            out->loop = (int)little(body + 44, 4);
            out->loop_end = (int)little(body + 48, 4) + 1;
        }
        at += 8 + length;
        if (length & 1 && at < size) ++at;
    }
    if (!out->samples) return because(error, "a WAV sound without samples");
    if (out->loop < 0 || out->loop >= out->loop_end || out->loop_end > out->count) out->loop = -1;
    return true;
}

uint8_t *soul_wav_write(const SoulSound *s, size_t *size)
{
    const uint32_t bytes = 2 * (uint32_t)s->count, extra = s->loop >= 0 ? 68 : 0;
    uint8_t *out = calloc(1, 44 + (size_t)bytes + extra), *p = out;
    if (!out) return NULL;
    memcpy(p, "RIFF", 4);
    put_little(p + 4, 36 + bytes + extra, 4);
    memcpy(p + 8, "WAVEfmt ", 8);
    p = put_little(p + 16, 16, 4);
    p = put_little(p, 1, 2);
    p = put_little(p, 1, 2);
    p = put_little(p, (uint32_t)s->rate, 4);
    p = put_little(p, (uint32_t)s->rate * 2, 4);
    p = put_little(p, 2, 2);
    p = put_little(p, 16, 2);
    memcpy(p, "data", 4);
    p = put_little(p + 4, bytes, 4);
    for (int i = 0; i < s->count; ++i) p = put_little(p, (uint16_t)s->samples[i], 2);
    if (extra) {
        memcpy(p, "smpl", 4);
        put_little(p + 4, 60, 4);
        put_little(p + 8 + 28, 1, 4);
        put_little(p + 8 + 44, (uint32_t)s->loop, 4);
        put_little(p + 8 + 48, (uint32_t)s->loop_end - 1, 4);
    }
    *size = 44 + (size_t)bytes + extra;
    return out;
}
