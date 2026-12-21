#ifndef MKMSZ_FIGHTER_IMAGE_H
#define MKMSZ_FIGHTER_IMAGE_H

#include "actors.h"

/* Fighter image type 5. Pattern offsets start after the last model. */
typedef struct {
    int pattern;
    u16 depth, pattern_widths[13], run_widths[3];
    int pattern_base[13], run_base[3];
} Model;

typedef struct {
    u16 rows, count;
    Model models[0];
} Table;

void decode_fighter_image_blocks(Table *table, u32 *source, int dimensions, u32 *out);

#endif
