#include "view_vector.h"

extern int view_scale, view_divisor;
extern struct { byte matrix[20]; Vec offset; } view_matrix;

signed char sfx_pan_at_fixed_x(int x)
{
    Vec input, out;
    int width, pan;
    input.x = x >> 8;
    input.y = 0;
    input.z = 0;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    transform_rotate_words(view_matrix.matrix, &input, &out);
    width = view_scale * 160 / view_divisor;
    pan = ((out.x << 8) / width) << 6 >> 8;
    pan += 63;
    if (pan < 0) pan = 0;
    else if (pan >= 128) pan = 127;
    return pan;
}
