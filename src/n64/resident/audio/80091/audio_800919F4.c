#include "audio_filter.h"

typedef struct { double offsets[8]; } RampTable;
extern const RampTable ramp_log_offsets;
extern const double field_800B4020, field_800B4028, field_800B4030, field_800B4038;
extern const double field_800B4040, field_800B4048, field_800B4050, field_800B4058;
extern const double field_800B4060, field_800B4068;

/* Inlined copy of synth_split_exponent with its own constant pool.
 * Passing those constants as arguments changes both allocations. */
static __inline__ double split_ratio(double value, int *power)
{
    double magnitude;
    *power = 0;
    if (value == 0)
        return value;
    magnitude = value > 0 ? value : -value;
    while (magnitude >= field_800B4030) {
        magnitude *= field_800B4038;
        (*power)++;
    }
    while (magnitude < field_800B4040) {
        magnitude += magnitude;
        (*power)--;
    }
    return value > 0 ? magnitude : -magnitude;
}

short synth_build_ramp(double level, double target, int samples, short *fraction)
{
    int power, steps;
    RampTable table;
    double ratio, factor, scale;
    short whole;
    /* Stock DIV.D executes even on the zero-duration path. Its result
     * is unused there. This relies on the target FP environment. */
    double inverse = field_800B4020 / samples;

    if (samples == 0) {
        if (level <= target) {
            *(unsigned short *)fraction = 0xFFFF;
            return 32767;
        }
        *fraction = 0;
        return 0;
    }
    if (target < field_800B4020)
        target = field_800B4020;
    if (level <= 0)
        level = field_800B4020;
    table = ramp_log_offsets;

    steps = inverse * field_800B4028;
    /* The positive mantissa selects one of eight bins in [0.5, 1). */
    ratio = split_ratio(target / level, &power);
    factor = (table.offsets[(int)(ratio * field_800B4048) - 8] + power) *
             field_800B4050 / field_800B4058 + field_800B4060;
    scale = field_800B4060;
    while (steps) {
        if (steps & 1)
            scale *= factor;
        steps >>= 1;
        factor *= factor;
    }
    /* One mixer update advances eight samples. */
    scale *= scale;
    scale *= scale;
    scale *= scale;
    whole = (short)(int)scale;
    *fraction = (short)(int)((scale - (float)whole) * field_800B4068);
    return whole;
}
