#ifndef MKMSZ_FIGHTER_IMAGE_H
#define MKMSZ_FIGHTER_IMAGE_H

#include "actors.h"

/* Fighter image type 5. Pattern offsets start after the last model. */
typedef struct {
    int pattern;
    u16 depth, widths[13], zeros[3];
    int base[13], run[3];
} Model;

typedef struct {
    u16 rows, count;
    Model models[0];
} Table;

void func_80065E00(Table *table, u32 *source, int dimensions, u32 *out);

#endif
