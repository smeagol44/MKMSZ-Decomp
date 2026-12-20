#ifndef MKMSZ_MATRIX_OPS_H
#define MKMSZ_MATRIX_OPS_H

#include "transform.h"

int vector_normalize_q12_short(int *in, short *out);
int vector_normalize_q12_word(int *in, int *out);
Transform *transform_multiply_rotation(short left[][3], short right[][3], Transform *out);
short (*transform_premultiply_rotation(short src[][3], short out[][3]))[3];
Transform *transform_set_translation(Transform *out, int *v);
Transform *transform_premultiply_z(int angle, Transform *out);
Transform *transform_rotation_xyz(short *angles, Transform *out);
Transform *transform_rotation_yxz(short *angles, Transform *out);
void transform_current_point(short *in, int *out, int *unused);
int view_project_packed_point(short *in, unsigned *out, int *unused, int *clipped);
Transform *transform_scale_columns(Transform *matrix, int *scale);

#endif
