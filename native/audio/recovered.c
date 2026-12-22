/* Host glue for the projected resident numerics. The bodies come unchanged
 * from matching C through project.py. The constants below are the values
 * of the corresponding resident rodata, all of them derivable: one-cent
 * frequency factors, powers of two, ln 2 and log2 of the eight bin centers
 * (17 + 2i) / 32 rounded to six decimals. None is read from the image. */
#include "wess.h"

#if !defined(__GNUC__)
#define __inline__ inline
#endif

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

int wess_samples_for_usec(int output_rate, int usec)
{
    Synth synth = {output_rate};
    return synth_samples_for_usec(&synth, usec);
}

int wess_aligned_samples_for_usec(int output_rate, int usec)
{
    Synth synth = {output_rate};
    return synth_aligned_samples_for_usec(&synth, usec);
}
