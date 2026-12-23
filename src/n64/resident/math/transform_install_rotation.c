#include "transform.h"
extern int field_80111DBC;
/* Two bits per coefficient, in row order. Unit positive entries set
 * the low bit, zeros set the high bit and all other entries leave 00. */
void transform_install_rotation(void *coefficients)
{
    unsigned short (*in)[3] = coefficients;
    int row, column, bit;
    float value;
    bit = 0;
    field_80111DBC = 0;
    for (row = 0; row < 3; row++) {
        for (column = 0; column < 3; column++) {
            short fixed;
            field_802C1768.m[row][column] = fixed = in[row][column];
            installed_rotation[row][column] = value = fixed * (1.0f / Q12_ONE);
            if (value == 1.0f) field_80111DBC |= 1 << bit;
            else if (value == 0.0f) field_80111DBC |= 2 << bit;
            bit += 2;
        }
    }
}
