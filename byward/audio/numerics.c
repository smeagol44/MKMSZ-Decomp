/* The driver's arithmetic. Every rounding step matters: note rates, ramps and
 * tick lengths have to come out as the original's. absolute-zero/tests/
 * audio_numerics.c compares each function with the matched original bit for
 * bit. The constants are mathematical: one-cent frequency factors, powers of
 * two, ln 2 and log2 of eight bin centers rounded to six decimals. */
#include <byward/wess.h>

size_t wess_delta(const uint8_t *stream, size_t size, uint32_t *delta)
{
    uint32_t value = 0;
    for (size_t i = 0; i < size; i++) {
        value = (stream[i] & 0x7Fu) + (value << 7);
        if (stream[i] & 0x80) continue;
        *delta = value;
        return i + 1;
    }
    return 0;
}

int wess_track_step(int16_t ticks_per_second, int16_t pulses_per_beat, int16_t beats_per_minute)
{
    /* Signed 16-bit inputs, but both divisions are unsigned. */
    return (int)((uint64_t)beats_per_minute * 65536 * (uint64_t)pulses_per_beat / 60 / (uint64_t)ticks_per_second);
}

float wess_pitch_ratio(int cents)
{
    float ratio = 1.0f, step = cents >= 0 ? 1.0005778074264526f : 0.999422550201416f;
    for (unsigned n = cents >= 0 ? (unsigned)cents : 0u - (unsigned)cents; n; n >>= 1) {
        if (n & 1) ratio *= step;
        step *= step;
    }
    return ratio;
}

int wess_samples_for_usec(int output_rate, int usec)
{
    float samples = (float)((float)usec * (float)output_rate / 1000000.0 + 0.5);
    return (int)samples;
}

int wess_aligned_samples_for_usec(int output_rate, int usec)
{
    return wess_samples_for_usec(output_rate, usec) & -16;
}

/* value = mantissa * 2^power with the mantissa in [0.5, 1). */
static double split(double value, int *power)
{
    *power = 0;
    while (value >= 1.0) {
        value *= 0.5;
        ++*power;
    }
    while (value < 0.5) {
        value += value;
        --*power;
    }
    return value;
}

int16_t wess_ramp_rate(double level, double target, int samples, uint16_t *fraction)
{
    static const double log_offset[8] = {-0.912537, -0.752072, -0.607683, -0.476438,
                                         -0.356144, -0.245112, -0.142019, -0.045804};
    if (!samples) {
        *fraction = level <= target ? 0xFFFF : 0;
        return level <= target ? 32767 : 0;
    }
    if (target < 1.0) target = 1.0;
    if (level <= 0) level = 1.0;
    int power;
    double ratio = split(target / level, &power);
    /* (1 + log2(ratio) ln 2 / 2^30) to the power of 2^30 / samples. */
    double factor = (log_offset[(int)(ratio * 16.0) - 8] + power) * 0.6931471805599453 / 1073741824.0 + 1.0;
    double scale = 1.0;
    for (int steps = (int)(1.0 / samples * 1073741824.0); steps; steps >>= 1) {
        if (steps & 1) scale *= factor;
        factor *= factor;
    }
    /* One mixer update advances eight samples. */
    scale *= scale;
    scale *= scale;
    scale *= scale;
    int16_t whole = (int16_t)(int)scale;
    *fraction = (uint16_t)(int)((scale - (float)whole) * 65535.0);
    return whole;
}

float wess_ramp_level(float level, int samples, int whole, int fraction)
{
    /* Apply the 16.16 factor once per complete group of eight samples. */
    samples >>= 3;
    if (!samples) return level;
    float factor = ((float)(int32_t)((uint32_t)whole << 16) + (float)(fraction & 0xFFFF)) / 65536.0f, scale = 1.0f;
    for (int bit = 0; bit < 32; bit++) {
        if (samples & 1) scale *= factor;
        samples >>= 1;
        if (!samples) break;
        factor *= factor;
    }
    return level * scale;
}
