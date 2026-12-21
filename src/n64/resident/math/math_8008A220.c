#include "angle_math.h"

extern const double field_800B3E18, field_800B3E20, field_800B3E28, field_800B3E30;
extern const double field_800B3E38, field_800B3E40, field_800B3E48, field_800B3E58, field_800B3E60;
extern const float field_800B3E50;

float sine_f32(float angle)
{
    union { float f; int i; } bits;
    int scale;
    double x, square, result, z;
    int period;
    float input = angle;

    /* Read exponent and high mantissa bit from the argument slot. */
    __asm__("" :: "m"(angle) : "memory");
    bits.f = angle;
    scale = bits.i >> 22;
    scale &= 0x1FF;
    if (scale < 0xFF) {
        x = input;
        if (scale >= 0xE6) {
            square = x * x;
            result = REDUCED_SINE(x, square, field_800B3E18, field_800B3E20, field_800B3E28, field_800B3E30);
            return result;
        }
        return input;
    }
    if (scale < 0x136) {
        x = input;
        z = x * field_800B3E38;
        period = z >= 0 ? (int)(z + field_800B3E58) : (int)(z - field_800B3E60);
        z = period;
        x = x - z * field_800B3E40;
        x -= z * field_800B3E48;
        square = x * x;
        result = REDUCED_SINE(x, square, field_800B3E18, field_800B3E20, field_800B3E28, field_800B3E30);
        if (!(period & 1))
            return (float)result;
        return -(float)result;
    }
    if (input != input)
        return field_800B4110;
    return field_800B3E50;
}
