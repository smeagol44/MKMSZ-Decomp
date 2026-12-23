/* Catmull-Rom paths in Q13 fixed point. */

void path_load_catmull_rom_numerator_q13(int *m)
{
    m[0] = -0x2000;
    m[1] = 0x6000;
    m[2] = -0x6000;
    m[3] = 0x2000;
    m[4] = 0x4000;
    m[5] = -0xA000;
    m[6] = 0x8000;
    m[7] = -0x2000;
    m[8] = -0x2000;
    m[9] = 0;
    m[10] = 0x2000;
    m[11] = 0;
    m[12] = 0;
    m[13] = 0x4000;
    m[14] = 0;
    m[15] = 0;
}

void path_weight_columns_q13(int *powers, int basis[4][4], int *out)
{
    int i, j;
    for (i = 0; i < 4; i++) {
        int sum = 0;
        for (j = 0; j < 4; j++) {
            sum += (powers[j] * basis[j][i]) >> 13;
        }
        out[i] = sum;
    }
}

void path_dot_q13(int *weights, int *samples, int *out)
{
    int sum = 0;
    int i;
    for (i = 0; i < 4; i++) {
        sum += (*weights++ * *samples++) >> 13;
    }
    *out = sum;
}
