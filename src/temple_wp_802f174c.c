#include "actors.h"
typedef struct {
    byte pad0[0x18];
    short f18, f1A, f1C, f1E, f20;
    u16 f22, f24;
} SrcRec;
typedef struct {
    byte pad0[0x10];
    short f10, f12, f14, f16, f18;
    u16 f1A, f1C;
} DstRec;
extern int func_80015F80(unsigned int n);
extern int func_80015FD8(int limit);

#define ABS(x) ((x) < 0 ? -(x) : (x))
void func_802F174C(DstRec *d, SrcRec *s)
{
    int v;
    v = s->f18;
    if (v >= 0) v = func_80015F80(v); else v = func_80015F80(-v);
    v += 50;
    d->f10 = s->f18 > 0 ? v : (s->f18 >= 0 ? 0 : -v);
    d->f12 = func_80015FD8(s->f1A);
    d->f14 = func_80015FD8(s->f1C);
    v = func_80015F80(ABS(s->f20));
    d->f18 = s->f20 > 0 ? v : (s->f20 >= 0 ? 0 : -v);
    d->f1A = s->f22;
    d->f1C = s->f24;
}
