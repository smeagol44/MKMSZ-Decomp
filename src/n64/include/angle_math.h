#ifndef MKMSZ_ANGLE_MATH_H
#define MKMSZ_ANGLE_MATH_H

extern float sine_f32(float);
extern float cosine_f32(float);
extern const float field_800B4110;

/* Both paths approximate sine after range reduction. Keep the four
 * double coefficients at their distinct addresses for each entry. */
#define REDUCED_SINE(x, square, c3, c5, c7, c9) \
    ((x) + (x) * (square) * ((((c9) * (square) + (c7)) * (square) + (c5)) * (square) + (c3)))

#endif
