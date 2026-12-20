#ifndef MKMSZ_PROJECTION_H
#define MKMSZ_PROJECTION_H

extern void matrix_identity_f32(float (*)[4]);
extern void matrix_frustum_f32(float (*)[4], float, float, float, float, float, float, float);
extern void matrix_pack_fixed(float (*)[4], unsigned *);
extern void matrix_pack_identity(unsigned *);

/* The packed identity expands both loops in place. The packed frustum
 * expands only the frustum and calls the two standalone helpers. Keep a
 * single emitted function per translation unit even without optimization.
 * Pass named operands, since the matrix and bounds occur more than once. */
#define MATRIX_IDENTITY(matrix) { \
    int i, j; \
    for (i = 0; i < 4; i++) \
        for (j = 0; j < 4; j++) \
            if (i == j) \
                matrix[i][j] = 1.0f; \
            else \
                matrix[i][j] = 0.0f; \
}

/* Signed 16.16, paired by row. The integer words precede all fractions. */
#define PACK_MATRIX(matrix, out) { \
    int i, j; \
    unsigned *upper = out; \
    unsigned *lower = upper + 8; \
    for (i = 0; i < 4; i++) { \
        for (j = 0; j < 2; j++) { \
            unsigned a = (int)(matrix[i][2 * j] * 65536.0f); \
            unsigned b = (int)(matrix[i][2 * j + 1] * 65536.0f); \
            *upper++ = (a & 0xFFFF0000) | (b >> 16); \
            *lower++ = ((a << 16) & 0xFFFF0000) | (b & 0xFFFF); \
        } \
    } \
}

#define MATRIX_FRUSTUM(matrix, left, right, bottom, top, near, far, scale) { \
    int i, j; \
    matrix_identity_f32(matrix); \
    matrix[0][0] = 2.0f * near / (right - left); \
    matrix[1][1] = 2.0f * near / (top - bottom); \
    matrix[2][0] = (right + left) / (right - left); \
    matrix[2][1] = (top + bottom) / (top - bottom); \
    matrix[2][2] = -(far + near) / (far - near); \
    matrix[2][3] = -1.0f; \
    matrix[3][2] = -2.0f * far * near / (far - near); \
    matrix[3][3] = 0; \
    for (i = 0; i < 4; i++) \
        for (j = 0; j < 4; j++) \
            matrix[i][j] *= scale; \
}

#endif
