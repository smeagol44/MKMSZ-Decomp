#include "view_vector.h"

extern int view_scale, view_divisor;
extern struct { byte matrix[20]; Vec offset; } view_matrix;

int actor_left_view(Actor *a, int margin)
{
    int xlimit = view_scale * 160 / view_divisor;
    int ylimit = view_scale * 120 / view_divisor;
    int xh, yh;
    Vec input, out;
    input.x = a->x >> 8;
    input.y = a->y >> 8;
    input.z = a->z >> 8;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    xh = xlimit / 2;
    yh = ylimit / 2;
    transform_rotate_words(view_matrix.matrix, &input, &out);
    if ((int)a->velocity_x < 0) {
        if (out.x < -xh - margin) return 1;
    } else if ((int)a->velocity_x > 0) {
        if (xh + margin < out.x) return 1;
    }
    if ((int)a->velocity_y < 0) {
        if (out.y < -yh - margin) return 1;
    } else if ((int)a->velocity_y > 0) {
        if (yh + margin < out.y) return 1;
    }
    return 0;
}
