void matrix_unpack_fixed(float (*matrix)[4], unsigned *words)
{
    int i, j;
    unsigned *low = words + 8;
    int fixed[2];

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            float a, b;
            fixed[0] = (*words & 0xFFFF0000) | (*low >> 16);
            fixed[1] = ((*words << 16) & 0xFFFF0000) | (*low & 0xFFFF);
            low++;
            words++;
            a = fixed[0] / 65536.0f;
            b = fixed[1] / 65536.0f;
            matrix[i][2 * j] = a;
            matrix[i][2 * j + 1] = b;
        }
    }
}
