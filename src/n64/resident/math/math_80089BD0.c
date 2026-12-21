#include "angle_math.h"

extern const double field_800B3DB8, field_800B3DC0, field_800B3DC8, field_800B3DD0;
extern const double field_800B3DD8, field_800B3DE0, field_800B3DE8, field_800B3DF8, field_800B3E00;
extern const float field_800B3DF0;

float cosine_f32(float angle)
{
    union { float f; int i; } bits;
    int scale;
    float input = angle;

    /* Read exponent and high mantissa bit from the argument slot. */
    __asm__("" :: "m"(angle) : "memory");
    bits.f = angle;
    scale = (bits.i >> 22) & 0x1FF;
    if (scale < 0x136) {
        double x = input > 0 ? input : -input;
        double z = x * field_800B3DD8 + field_800B3DF8;
        int period = z >= 0 ? (int)(z + field_800B3DF8) : (int)(z - field_800B3DF8);
        double square, result;
        /* The pi/2 shift turns the sine polynomial into cosine. */
        z = period;
        z -= field_800B3E00;
        x -= z * field_800B3DE0;
        x -= z * field_800B3DE8;
        square = x * x;
        result = REDUCED_SINE(x, square, field_800B3DB8, field_800B3DC0, field_800B3DC8, field_800B3DD0);
        if (!(period & 1))
            return (float)result;
        return -(float)result;
    }
    if (input != input)
        return field_800B4110;
    return field_800B3DF0;
}
