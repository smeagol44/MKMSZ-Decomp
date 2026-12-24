/* VADPCM decoding of the bank's order-2, eight-predictor waveforms.
 * Written from the public description of the format. Each nine-byte
 * frame has a header (scale exponent, predictor) and sixteen signed
 * nibbles, predicted in two groups of eight. The stock loop records store
 * the decoder output of the frame that contains the loop start. Native
 * tests check every such record against this decoder. */
#include <byward/wess.h>

#include <stdlib.h>

static int16_t clamp16(int64_t x) { return (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }

void wess_vadpcm_frame(const WessBook *book, const uint8_t frame[9], int16_t history[2], int16_t out[16])
{
    int scale = 1 << (frame[0] >> 4);
    int predictor = frame[0] & 15;
    if (predictor >= book->predictors) predictor = 0;
    const int16_t *c0 = book->coef + 16 * predictor, *c1 = c0 + 8;
    int32_t residual[16];
    for (int i = 0; i < 8; i++) {
        int hi = frame[1 + i] >> 4, lo = frame[1 + i] & 15;
        residual[2 * i] = (hi >= 8 ? hi - 16 : hi) * scale;
        residual[2 * i + 1] = (lo >= 8 ? lo - 16 : lo) * scale;
    }
    for (int group = 0; group < 2; group++) {
        const int32_t *r = residual + 8 * group;
        int16_t *o = out + 8 * group;
        for (int j = 0; j < 8; j++) {
            /* Arithmetic right shift of the accumulator, as in the format's
             * reference decoder. C11 leaves it implementation defined, so
             * divide toward negative infinity explicitly. */
            int64_t acc = (int64_t)c0[j] * history[0] + (int64_t)c1[j] * history[1];
            for (int k = 0; k < j; k++) acc += (int64_t)c1[j - k - 1] * r[k];
            acc += (int64_t)r[j] * 2048;
            int64_t q = acc >= 0 ? acc / 2048 : -((-acc + 2047) / 2048);
            o[j] = clamp16(q);
        }
        history[0] = o[6];
        history[1] = o[7];
    }
}

int wess_decode_wave(const WessBank *bank, int wave, int16_t **out)
{
    *out = NULL;
    if (wave < 0 || wave >= bank->wave_count) return -1;
    const WessWave *w = &bank->waves[wave];
    if (w->kind > 1 || (size_t)w->offset + w->length > bank->sample_size) return -1;
    if (w->kind == 1) { /* the host's own addition: plain samples, big-endian */
        const uint8_t *from = bank->samples + w->offset;
        const int count = (int)(w->length / 2);
        int16_t *plain = malloc(sizeof *plain * (size_t)(count ? count : 1));
        if (!plain) return -1;
        for (int i = 0; i < count; i++) plain[i] = (int16_t)(from[2 * i] << 8 | from[2 * i + 1]);
        *out = plain;
        return count;
    }
    /* Lengths are rounded up to an even byte count. */
    int frames = (int)(w->length / 9);
    int16_t *pcm = malloc(sizeof *pcm * (size_t)(frames ? frames * 16 : 1));
    if (!pcm) return -1;
    int16_t history[2] = {0, 0};
    const uint8_t *data = bank->samples + w->offset;
    for (int f = 0; f < frames; f++)
        wess_vadpcm_frame(&bank->books[wave], data + 9 * f, history, pcm + 16 * f);
    *out = pcm;
    return frames * 16;
}
