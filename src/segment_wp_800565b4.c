#include "actors.h"
extern int func_80015F80(int);
extern int func_80015FD8(int limit);
typedef struct { byte pad[0x10]; short x, y, z, pad16, a, b, c; } Out;
typedef struct { byte pad[0x18]; short x, y, z, pad1E, pad20, b; } In;
void func_800565B4(Out *o, In *in)
{
    o->x = func_80015FD8(in->x);
    o->y = -func_80015F80(in->y) - 0x22;
    o->z = func_80015FD8(in->z);
    o->a = 0;
    o->b = in->b;
    o->c = 0;
}
