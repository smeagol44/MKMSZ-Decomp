#include "path_spline.h"

extern int sqrt_unsigned_via_float(unsigned int);

#define SQR(x) ((u32)(x) * (x))

/* Compare XZ distance at the two ends of a 16.16 interval. Each
 * refinement replaces the farther endpoint, with ties advancing low.
 * The two unused rows mirror the derivative workspace in 80027878. */
int path_refine_actor_parameter(Path *path, Actor *actor, Controller *c, int id)
{
    int powers[4], unused1[4], coords[4], weights[4], unused2[4];
    volatile int scratch;
    int startX, startY, startZ, endX, endY, endZ;
    int i, low, high, t, index;
    u32 left, right;

    path_load_catmull_rom_numerator_q13(field_800B8C80.flat);
    low = 0;
    high = (((u32)path->count - 1) << 16) | 0xFFFF;
    i = 16;
    do {
        t = low & 0xFFFF;
        t >>= 3;
        FILL(powers, ((t * t >> 13) * t) >> 13, t * t >> 13, t, 0x2000);
        index = ((int)((u32)low - 0x10000) >> 16) + 1;
        path_weight_columns_q13(powers, field_800B8C80.matrix, weights);
        HALVE(weights);
        POSITION(index - 1, start);

        t = high & 0xFFFF;
        t >>= 3;
        FILL(powers, ((t * t >> 13) * t) >> 13, t * t >> 13, t, 0x2000);
        index = ((int)((u32)high - 0x10000) >> 16) + 1;
        path_weight_columns_q13(powers, field_800B8C80.matrix, weights);
        HALVE(weights);
        POSITION(index - 1, end);

        left = SQR((u32)(actor->x >> 8) - startX) + SQR((u32)(actor->z >> 8) - startZ);
        right = SQR((u32)(actor->x >> 8) - endX) + SQR((u32)(actor->z >> 8) - endZ);
        if (sqrt_unsigned_via_float(left) < sqrt_unsigned_via_float(right))
            high = (int)((u32)high + low) >> 1;
        else
            low = (int)((u32)high + low) >> 1;
    } while (i-- > 0);
    actor->path_position = high;
    actor->previous_path_position = high;
    return 1;
}
