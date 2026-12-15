#include "actors.h"

typedef struct { int x, y, z, pad; } Vec;
extern int view_scale, view_divisor;
extern struct { byte matrix[20]; Vec offset; } view_matrix;
extern void func_80024754(byte *, Vec *, Vec *);

signed char func_80064FA4(void)
{
    Vec input, out;
    int width, pan;
    input.x = g_current_controller->actor->x >> 8;
    input.y = g_current_controller->actor->y >> 8;
    input.z = g_current_controller->actor->z >> 8;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    func_80024754(view_matrix.matrix, &input, &out);
    width = view_scale * 160 / view_divisor;
    pan = ((out.x << 8) / width) << 6 >> 8;
    pan += 63;
    if (pan < 0) pan = 0;
    else if (pan >= 128) pan = 127;
    return pan;
}
