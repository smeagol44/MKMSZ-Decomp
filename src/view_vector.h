#ifndef MKMSZ_VIEW_VECTOR_H
#define MKMSZ_VIEW_VECTOR_H

#include "actors.h"

/* The projection callers reserve a fourth word. The model path uses
 * three-word arrays or the translation inside a larger transform. */
typedef struct { int x, y, z, pad; } Vec;
void transform_rotate_words(byte *matrix, void *input, void *output);

#endif
