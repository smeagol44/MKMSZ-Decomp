/* Coefficients in the same row order as path_load_catmull_rom_numerator_q13. */
void path_load_bezier_basis_q8(int *m)
{
    m[0] = -0x100;
    m[1] = 0x300;
    m[2] = -0x300;
    m[3] = 0x100;
    m[4] = 0x300;
    m[5] = -0x600;
    m[6] = 0x300;
    m[7] = 0;
    m[8] = -0x300;
    m[9] = 0x300;
    m[10] = 0;
    m[11] = 0;
    m[12] = 0x100;
    m[13] = 0;
    m[14] = 0;
    m[15] = 0;
}

void path_load_bspline_numerator_q13(int *m)
{
    m[0] = -0x2000;
    m[1] = 0x6000;
    m[2] = -0x6000;
    m[3] = 0x2000;
    m[4] = 0x6000;
    m[5] = -0xC000;
    m[6] = 0x6000;
    m[7] = 0;
    m[8] = -0x6000;
    m[9] = 0;
    m[10] = 0x6000;
    m[11] = 0;
    m[12] = 0x2000;
    m[13] = 0x8000;
    m[14] = 0x2000;
    m[15] = 0;
}
