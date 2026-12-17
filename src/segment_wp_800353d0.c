#include "actors.h"

typedef struct { int x, y, z, pad; } Vec;
extern int view_scale, view_divisor;
extern struct { byte matrix[20]; Vec offset; } view_matrix;
extern void func_80024754(byte *, Vec *, Vec *);

int func_800353D0(int x, int y, int z)
{
    int xlimit = view_scale * 160 / view_divisor;
    int ylimit = view_scale * 120 / view_divisor;
    Vec input, out;
    input.x = x;
    input.y = y;
    input.z = z;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    func_80024754(view_matrix.matrix, &input, &out);
    xlimit += 48;
    ylimit += 48;
    if ((out.x < 0 ? -out.x : out.x) > xlimit) return 1;
    if ((out.y < 0 ? -out.y : out.y) > ylimit) return 1;
    return 0;
}
