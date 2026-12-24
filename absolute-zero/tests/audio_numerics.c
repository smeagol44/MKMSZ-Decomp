/* Byward's WESS arithmetic against the matched resident C, bit for bit.
 * project_audio.py copies the original bodies unchanged into the build tree.
 * The constants below are the values of the corresponding resident rodata. */
#include <byward/wess.h>
#include <stdio.h>
#include <string.h>

#if !defined(__GNUC__)
#define __inline__ inline
#endif
/* Both sides have a function of this name. */
#define wess_pitch_ratio original_pitch_ratio

typedef struct { int outputRate; } Synth;

unsigned field_800BC9B0;
unsigned char field_800BC9B4;
float field_800A8200 = 1.0f; /* 22050.0f / 22050 in wess_set_pitch_scale */
const float field_800B3D44 = 1.0005778074264526f, field_800B3D48 = 0.999422550201416f;
const double field_800B3D70 = 1000000.0, field_800B3D78 = 0.5;
const double field_800B3D80 = 1000000.0, field_800B3D88 = 0.5;
const double field_800B4020 = 1.0, field_800B4028 = 1073741824.0, field_800B4030 = 1.0;
const double field_800B4038 = 0.5, field_800B4040 = 0.5, field_800B4048 = 16.0;
const double field_800B4050 = 0.6931471805599453, field_800B4058 = 1073741824.0;
const double field_800B4060 = 1.0, field_800B4068 = 65535.0;

#if defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif
#include "recovered_audio.inc"

const RampTable ramp_log_offsets = {
    {-0.912537, -0.752072, -0.607683, -0.476438, -0.356144, -0.245112, -0.142019, -0.045804}};
#undef wess_pitch_ratio

static unsigned long long state = 1;
static uint32_t draw(void)
{
    state = state * 6364136223846793005u + 1442695040888963407u;
    return (uint32_t)(state >> 32);
}

static unsigned failures;
static void same(const char *what, double a, double b, const void *x, const void *y, size_t n)
{
    if (memcmp(x, y, n) && failures++ < 20) printf("%s: %.17g, original %.17g\n", what, a, b);
}
#define SAME(what, a, b) same(what, (double)(a), (double)(b), &(a), &(b), sizeof(a))

int main(void)
{
    for (int cents = -20000; cents <= 20000; cents++) {
        const float a = wess_pitch_ratio(cents), b = original_pitch_ratio(cents);
        SAME("pitch", a, b);
    }
    for (unsigned i = 0; i < 400000; i++) {
        /* What a bank can hold: tempo and resolution are positive. */
        const short rate = (short)(draw() % 32767 + 1), pulses = (short)draw(), beats = (short)draw();
        const int a = wess_track_step(rate, pulses, beats), b = wess_compute_track_step(rate, pulses, beats);
        SAME("track step", a, b);
        const int hz = (int)(draw() % 96000 + 1), usec = (int)(draw() % 20000000);
        Synth synth = {hz};
        const int c = wess_samples_for_usec(hz, usec), d = _timeToSamplesNoRound(&synth, usec);
        const int e = wess_aligned_samples_for_usec(hz, usec), f = _timeToSamples(&synth, usec);
        SAME("samples", c, d);
        SAME("aligned samples", e, f);
        /* Levels as the mixer passes them, and any duration. */
        const int level = (int)(draw() % 65536) - 32768, target = (int)(draw() % 32768);
        const int samples = (int)(draw() % 8 ? draw() % 100000 * 16 : draw() % 3);
        uint16_t g = 0;
        short h = 0;
        const int16_t j = wess_ramp_rate(level, target, samples, &g);
        const short k = _getRate(level, target, samples, &h);
        SAME("ramp rate", j, k);
        same("ramp fraction", g, (uint16_t)h, &g, &h, 2);
        const int part = (int)(draw() & 0xFFFF), whole = (short)(draw() % 4 ? draw() % 3 : draw());
        const float l = wess_ramp_level((float)level, samples, whole, part);
        const float m = _getVol((float)level, samples, whole, part);
        SAME("ramp level", l, m);
        unsigned char stream[8];
        for (unsigned n = 0; n < 8; n++)
            stream[n] = (unsigned char)(draw() | (n < draw() % 5 ? 0x80 : 0));
        stream[7] &= 0x7F;
        unsigned original;
        uint32_t delta = 0;
        const size_t used = (size_t)(wess_decode_delta(stream, &original) - stream);
        const size_t mine = wess_delta(stream, sizeof stream, &delta);
        SAME("delta length", mine, used);
        SAME("delta", delta, original);
    }
    printf("WESS arithmetic: %u differences\n", failures);
    return failures != 0;
}
