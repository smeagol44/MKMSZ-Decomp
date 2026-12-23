/* Vector lengths, angles and projections. */
#include "actors.h"

extern int vector_length_estimate(int);
extern int angle_from_q12_slope(int);
extern int field_800A4E30[];

/* Direction in 4096 units per turn. The second axis is inverted and
 * the fourth quadrant can produce a negative result. Form the Q12
 * numerator modulo one word before the stock signed division. */
int angle_from_inverted_y(int x, int y)
{
    if (x == 0) {
        if (y == 0)
            return 0;
        return (y > 0) ? 0xC00 : 0x400;
    }
    if (x < 0)
        return angle_from_q12_slope((int)(-(unsigned)y << 12) / x) + 0x800;
    return angle_from_q12_slope((int)(-(unsigned)y << 12) / x);
}

void vector_normalize_xy(int *v, int *out) {
    int len = v[0] * v[0] + v[1] * v[1];
    if (len == 0 || (len = vector_length_estimate(len)) == 0) {
        len = 1;
    }
    out[0] = (v[0] << 17) / len;
    out[1] = (v[1] << 17) / len;
    out[2] = 0;
}

/* Search positive Q12 tangent thresholds. At and beyond the last
 * threshold, even a negative slope returns the positive quarter turn. */
int angle_from_q12_slope(int slope)
{
    int magnitude;
    int i;

    magnitude = slope < 0 ? -slope : slope;
    for (i = 1; i < 0x400; i++) {
        if (magnitude < field_800A4E30[i]) {
            if (slope >= 0)
                return i - 1;
            return 1 - i;
        }
    }
    return 0x400;
}
