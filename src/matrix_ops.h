#ifndef MKMSZ_MATRIX_OPS_H
#define MKMSZ_MATRIX_OPS_H

#include "transform.h"

int func_80070828(int *in, short *out);
int func_80070934(int *in, int *out);
Transform *func_80070A28(short left[][3], short right[][3], Transform *out);
short (*func_80070B30(short src[][3], short out[][3]))[3];
Transform *func_80070BA8(Transform *out, int *v);
Transform *func_80070BC8(int angle, Transform *out);
Transform *func_80070C44(short *angles, Transform *out);
Transform *func_80070D88(short *angles, Transform *out);
void func_80070ECC(short *in, int *out, int *unused);
int func_80070FD0(short *in, unsigned *out, int *unused, int *clipped);

#endif
