#ifndef MKMSZ_TRANSFORM_H
#define MKMSZ_TRANSFORM_H

enum { Q12_SHIFT = 12, Q12_ONE = 1 << Q12_SHIFT };

/* The current 3x3 rotation at 801114F8 and the translation after it, plus the
 * fixed-point copy kept in field_802C1768. Shared by the matrix helpers. */
typedef struct {
    short m[3][3]; /* Signed Q12 coefficients in row order. */
    int x, y, z;   /* Translation at +0x14 after two padding bytes. */
} Transform;

extern Transform field_802C1768;
extern float installed_rotation[3][3];
extern float installed_translation_x, installed_translation_y, installed_translation_z;

typedef char check_transform[sizeof(Transform) == 0x20 ? 1 : -1];

#endif
